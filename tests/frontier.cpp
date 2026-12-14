#include "game.h"
#include <cstdio>

using namespace riven;

constexpr int endTick=20*60*20;
constexpr int drawCode=4;
using Scores=std::array<int,4>;

static bool failed(Game& g,const char* reason,int side=-1){
    std::printf("%s | %d players | tick %d | FAILED: %s",g.nav.name(),g.players,g.ticks,reason);
    if(side>=0)std::printf(" (side %d)",side);
    std::puts("");
    return false;
}

struct Accounting {
    int hqs=0,units=0,cap=0,load=0,reserved=0,income=0,held=0;
    bool core=false;
};

// Rebuild each team's budget and score from the live entities. No opposing
// teams share a power reservation, a capture weight or an outpost tick.
static bool checkTick(Game& g,Scores& scores,Scores& peak){
    Accounting totals[4]{};
    std::array<Scores,5> weights{};
    for(auto& e:g.all){
        if(e.side<0||e.side>=g.players)return failed(g,"inactive side has an entity",e.side);
        if(!std::isfinite(e.p.x+e.p.z+e.hp+e.shield)||e.hp<=0||
            e.p.x<0||e.p.x>=g.nav.W||e.p.z<0||e.p.z>=g.nav.H)return failed(g,"invalid entity",e.side);
        auto& a=totals[e.side];
        if(trainedUnit(e.k))++a.units;
        if(e.progress<1)continue;
        a.cap+=supply(e.k);a.load+=drain(e.k);
        if(e.k==HQ){++a.hqs;a.income+=2;}
        if(e.k==Mine)a.income+=e.wet?6:4;
        if(e.k==Core)a.core=true;
        if(g.producing(e)){
            if(e.queue.empty()||e.built<0)return failed(g,"invalid running job",e.side);
            a.reserved+=drain(e.queue.front());
        }
        if(!e.up()||!e.mobile()||e.plane()||e.reboot)continue;
        for(size_t i=0;i<weights.size();++i)
            if(sq(e.p-g.beacons[i].p)<=Beacon::radius*Beacon::radius)
                weights[i][e.side]+=captureWeight(e.k,e.fixed);
    }
    for(size_t i=0;i<weights.size();++i){
        auto& b=g.beacons[i];auto& w=weights[i];
        if(b.owner < -1||b.owner>=g.players||w!=b.weight)return failed(g,"outpost owner or weights");
        if(!std::isfinite(b.claim)||b.claim<0||b.claim>1||b.claimant < -1||b.claimant>=g.players||
            (b.owner>=0&&b.claimant!=b.owner))return failed(g,"capture progress");
        int present=0,strongestRival=0;
        for(int s=0;s<g.players;++s){
            if(w[s])++present;
            if(s!=b.owner)strongestRival=max(strongestRival,w[s]);
        }
        bool scoresNow=b.owner>=0&&(!present||w[b.owner]>strongestRival);
        if(b.contested!=(present>1)||b.scoring()!=scoresNow)return failed(g,"outpost eligibility");
        if(scoresNow){++totals[b.owner].held;++scores[b.owner];}
    }
    for(int s=0;s<4;++s){
        auto& a=totals[s];auto& t=g.team[s];
        if(a.hqs!=int(s<g.players)||a.units!=t.units||a.core!=t.core)return failed(g,"roster or tech",s);
        if(t.cap!=a.cap||t.load!=a.load||t.reserved!=a.reserved||a.reserved>max(0,a.cap-a.load))
            return failed(g,"power or reservations",s);
        if(!std::isfinite(t.metal)||t.metal<0||t.income!=(a.income+a.held)*g.rate())
            return failed(g,"metal or income",s);
        if(t.held!=a.held||t.outpostTicks!=scores[s])return failed(g,"outpost total",s);
        peak[s]=max(peak[s],a.units);
    }
    return true;
}

static bool match(MapId map,int players,bool fixed,Difficulty level){
    Game g;
    g.nav.load(map);g.players=players;g.stationary=fixed;g.difficulty=level;
    g.reset(MatchMode::Frontier);g.bots[0]=true;
    if(g.mode!=MatchMode::Frontier||g.players!=players||int(g.all.size())!=players)
        return failed(g,"initial roster");
    for(int s=0;s<players;++s){
        auto* h=g.find(s,HQ);
        if(!h||h->fixed!=fixed||!g.bots[s]||g.team[s].outpostTicks)return failed(g,"HQ or AI setup",s);
        for(int i=0;i<s;++i)if(dist(h->p,g.find(i,HQ)->p)<Beacon::radius)return failed(g,"shared spawn",s);
    }
    for(size_t i=0;i<g.beacons.size();++i){
        V p=g.beacons[i].p;
        if(g.nav.coast(p)<=0||g.nav.island(p)!=(i==4))return failed(g,"outpost placement");
        for(size_t j=0;j<i;++j)if(dist(p,g.beacons[j].p)<2*Beacon::radius)return failed(g,"overlapping outposts");
    }
    Scores scores{},peak{};
    for(int tick=1;tick<=endTick;++tick){
        if(g.winner!=-1)return failed(g,"premature finish");
        g.step();
        if(g.ticks!=tick||g.time!=tick*dt)return failed(g,"simulation clock");
        if(!checkTick(g,scores,peak))return false;
    }
    int best=*std::max_element(scores.begin(),scores.begin()+players);
    int expected=drawCode,leaders=0,scorers=0;
    std::printf("%s | %d players | %s | %s | %.2fs | score (peak units)",g.nav.name(),
        players,levelName(level),fixed?"Fixed":"Mech",g.time);
    for(int s=0;s<players;++s){
        if(scores[s]==best){expected=s;++leaders;}
        if(scores[s])++scorers;
        std::printf(" %d (%d)",scores[s],peak[s]);
    }
    if(leaders>1)expected=drawCode;
    std::printf(" | winner %d\n",g.winner);
    std::fflush(stdout);
    for(int s=0;s<players;++s)if(peak[s]<2)return failed(g,"AI failed to deploy",s);
    if(scorers<2)return failed(g,"fewer than two teams scored");
    if(g.time!=1200||g.winner!=expected)return failed(g,"wrong winner or deadline");
    g.step();
    if(g.ticks!=endTick||g.winner!=expected)return failed(g,"simulation continued after finish");
    return true;
}

// The strongest rival matters, even when several opponents occupy the ring.
// Draws always use 4, leaving index 2 available for the third player.
static bool rules(){
    Game g;
    g.nav.load(MapId::Badlands);
    Beacon b{};
    b.owner=3;b.weight={2,1,2,3};
    if(!b.scoring())return failed(g,"strongest owner");
    b.weight[2]=3;
    if(b.scoring())return failed(g,"equal weights");
    for(int players:{2,3,4}){
        g.players=players;g.reset(MatchMode::Frontier);
        for(int s=0;s<players;++s)g.bots[s]=false;
        g.team[0].outpostTicks=g.team[players-1].outpostTicks=10;
        g.ticks=endTick-1;g.step();g.step();
        if(g.ticks!=endTick||g.winner!=drawCode)return failed(g,"draw failed");
    }
    g.reset(MatchMode::Frontier);
    for(int s=0;s<4;++s)g.bots[s]=false;
    g.team[2].outpostTicks=10;
    g.ticks=endTick-1;g.step();
    if(g.winner!=2)return failed(g,"third player win");
    // One scout's sight must not reveal the fourth side to either other player.
    g.reset(MatchMode::Frontier);
    auto* hq=g.find(3,HQ);
    if(!hq)return failed(g,"missing fourth HQ");
    auto& scout=g.add(1,Jet,hq->p);
    g.scan();
    if(g.seen(*hq,1)!=2||g.seen(*hq,0)||g.seen(*hq,2))return failed(g,"shared sight");
    scout.p=g.nav.home(1);
    g.scan();
    if(g.seen(*hq,1))return failed(g,"stale sight");
    for(auto map:{MapId::Badlands,MapId::Delta}){
        g.nav.load(map);g.reset(MatchMode::Frontier);
        Surface bank=map==MapId::Badlands?Surface::Salt:Surface::Reeds;
        if(std::count(g.nav.tiles.begin(),g.nav.tiles.end(),bank)<500)return failed(g,"missing biome");
        auto& engineer=g.add(0,Engineer,g.nav.home(0));
        for(auto seam:g.seams){
            V p=seam;
            auto why=g.place(engineer,Mine,p,false);
            if(!why.empty()||dist(p,seam)>.01f)return failed(g,"blocked deposit");
        }
        V nearIsland=V{110,60}*g.nav.scale;
        V target=g.nav.snap(nearIsland,Shallow);
        if(dist(target,g.nav.middle)<12*g.nav.scale)return failed(g,"unreachable ocean order");
        auto* mech=g.find(0,HQ);
        V wreck=g.beacons[0].p+V{10,4};
        if(g.place(*mech,Factory,wreck,false)!="Leave the abandoned base clear")return failed(g,"factory on ruins");
        g.ticks=12500;g.step();g.hit(*mech,5000);g.step();
        if(mech->reboot<19)return failed(g,"lost HQ skipped recovery after 10 minutes");
        if(map==MapId::Delta){
            V start{32.5f,198.5f};
            mech->p=start;mech->reboot=0;
            g.command(*mech,g.beacons[2].p);
            for(int tick=0;tick<100;++tick)g.step();
            if(dist(start,mech->p)<5)return failed(g,"mech stuck at wetland corner");
        }
    }
    return true;
}

int main(int argc,char** argv){
    bool smoke=argc==2&&string(argv[1])=="smoke";
    if(argc!=1&&!smoke){std::puts("Usage: frontier [smoke]");return 2;}
    if(!rules())return 1;
    if(smoke)return match(MapId::Badlands,4,false,Difficulty::Medium)?0:1;
    for(auto map:{MapId::Badlands,MapId::Delta})for(int players:{2,3,4}){
        bool fixed=(map==MapId::Delta)!=(players==3);
        auto level=players==2?Difficulty::Hard:players==3?Difficulty::Easy:Difficulty::Medium;
        if(!match(map,players,fixed,level))return 1;
    }
    std::puts("6 / 6 Frontier matches passed");
    return 0;
}
