#include "game.h"
#include <cstdio>

using namespace riven;

constexpr int endTick=20*60*20;
using Scores=std::array<int,maxSides>;

static bool failed(Game& g,const char* reason,int side=-1){
    std::printf("%s | %d players | %d outposts | tick %d | FAILED: %s",
        g.nav.name(),g.players,int(g.beacons.size()),g.ticks,reason);
    if(side>=0)std::printf(" (side %d)",side);
    std::puts("");
    return false;
}

struct Accounting {
    int hqs=0,units=0,cap=0,load=0,reserved=0,held=0;
    float income=0;
    bool core=false;
};

// Rebuild each team's budget and score from the live entities. No opposing
// teams share a power reservation, a capture weight or an outpost tick.
static bool checkTick(Game& g,Scores& scores,Scores& bonus,Scores& peak){
    Accounting totals[maxSides]{};
    for(int side=0;side<g.players;++side){
        const auto& t=g.team[side];
        for(size_t i=0;i<t.satellites.size();++i)
            if(t.satellites[i].until>g.ticks)totals[side].load+=satelliteSpecs[i].power;
        if(t.nuke.stage==NukeStage::Building&&!t.nuke.paused)totals[side].reserved+=nukePower;
    }
    std::array<Scores,maxOutposts> weights{};
    for(auto& e:g.all){
        if(e.side<0||e.side>=g.players)return failed(g,"inactive side has an entity",e.side);
        if(!std::isfinite(e.p.x+e.p.z+e.hp+e.shield)||e.hp<=0||
            e.p.x<0||e.p.x>=g.nav.W||e.p.z<0||e.p.z>=g.nav.H)return failed(g,"invalid entity",e.side);
        auto& a=totals[e.side];
        if(trainedUnit(e.k))++a.units;
        if(e.progress<1)continue;
        if(e.k==HQ)++a.hqs;
        a.load+=e.upkeep();
        if(e.disabledUntil<=g.ticks){
            a.cap+=e.output();
            if(e.k==HQ)a.income+=2;
            if(e.k==Mine)a.income+=e.extraction()*g.mineBonus(e.side,e.wet);
            if(e.k==Core)a.core=true;
        }
        if(g.producing(e)){
            if(e.queue.empty()||e.built<0)return failed(g,"invalid running job",e.side);
            a.reserved+=e.queue.front().power();
        }
        if(!e.up()||e.reboot)continue;
        for(size_t i=0;i<g.beacons.size();++i)
            if(sq(e.p-g.beacons[i].p)<=Beacon::radius*Beacon::radius)
                weights[i][e.side]+=captureWeight(e.k,e.fixed);
    }
    for(size_t i=0;i<g.beacons.size();++i){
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
        if(!std::isfinite(t.metal)||t.metal<0||t.income!=(a.income+a.held)*g.rate()){
            std::printf("Metal %.3f income %.3f expected %.3f\n",t.metal,t.income,(a.income+a.held)*g.rate());
            return failed(g,"metal or income",s);
        }
        int extra=a.held==int(g.beacons.size())?a.held:0;
        bonus[s]+=extra;
        scores[s]+=extra;
        if(t.held!=a.held||t.outpostTicks!=scores[s]||t.pointsPerSecond()!=a.held+extra)
            return failed(g,"outpost total or rate",s);
        if(t.bonusTicks!=bonus[s])return failed(g,"sweep bonus",s);
        int sum=0;
        for(int value:t.byOutpost)sum+=value;
        if(sum+bonus[s]!=scores[s])return failed(g,"points by outpost",s);
        peak[s]=max(peak[s],a.units);
    }
    return true;
}

static bool match(MapId map,int players,bool fixed,Difficulty level,int outposts=5){
    Game g;
    g.nav.load(map);g.players=players;g.stationary=fixed;g.difficulty=level;
    auto settings=defaultMatches()[int(MatchMode::Frontier)];
    settings.outposts=outposts;
    g.reset(MatchMode::Frontier,settings);g.bots[0]=true;
    if(g.mode!=MatchMode::Frontier||g.players!=players||int(g.all.size())!=players)
        return failed(g,"initial roster");
    if(int(g.beacons.size())!=outposts||outposts>maxOutposts)return failed(g,"wrong outpost count");
    for(int s=0;s<players;++s){
        auto* h=g.find(s,HQ);
        if(!h||h->fixed!=fixed||!g.bots[s]||g.team[s].outpostTicks)return failed(g,"HQ or AI setup",s);
        if(g.team[s].byOutpost.size()!=g.beacons.size())return failed(g,"scorecard size",s);
        for(int i=0;i<s;++i)if(dist(h->p,g.find(i,HQ)->p)<Beacon::radius)return failed(g,"shared spawn",s);
    }
    for(size_t i=0;i<g.beacons.size();++i){
        V p=g.beacons[i].p;
        if(g.nav.coast(p)<=0||g.nav.island(p)!=(i==4||(outposts>5&&i==5)))return failed(g,"outpost placement");
        for(int s=0;s<players;++s){
            V from=g.nav.home(s);
            if(dist(from,p)<2*Beacon::radius||g.access(Engineer,from,p)!=Access::Direct||
               g.access(Tank,from,p,Beacon::radius)!=(g.nav.island(p)?Access::Ferry:Access::Direct))
                return failed(g,"unreachable or overlapping objective",s);
            if(g.nav.island(p)&&g.access(Boat,g.harbor[s],p,Beacon::radius)!=
               (outposts==5?Access::Blocked:Access::Direct))
                return failed(g,"unexpected island route from harbor",s);
            V reflected=g.nav.mirror(p,s);
            if(std::none_of(g.beacons.begin(),g.beacons.end(),[&](const auto& b){return dist(b.p,reflected)<.01f;}))
                return failed(g,"unbalanced approaches",s);
        }
        for(size_t j=0;j<i;++j)if(dist(p,g.beacons[j].p)<2*Beacon::radius)return failed(g,"overlapping outposts");
    }
    Scores scores{},bonus{},peak{};
    for(int tick=1;tick<=endTick;++tick){
        if(g.winner!=-1)return failed(g,"premature finish");
        g.step();
        if(g.ticks!=tick||g.time!=tick*dt)return failed(g,"simulation clock");
        if(!checkTick(g,scores,bonus,peak))return false;
    }
    int best=*std::max_element(scores.begin(),scores.begin()+players);
    int expected=g.drawCode(),leaders=0,scorers=0;
    std::printf("%s | %d players | %d outposts | %s | %s | %.2fs | score (peak units)",g.nav.name(),
        players,outposts,levelName(level),fixed?"Fixed":"Mech",g.time);
    bool extraScored=false;
    for(int s=0;s<players;++s){
        if(scores[s]==best){expected=s;++leaders;}
        if(scores[s])++scorers;
        for(int i=5;i<outposts;++i)if(g.team[s].byOutpost[i])extraScored=true;
        std::printf(" %d (%d)",scores[s],peak[s]);
    }
    if(leaders>1)expected=g.drawCode();
    std::printf(" | winner %d\n",g.winner);
    std::fflush(stdout);
    for(int s=0;s<players;++s)if(peak[s]<2)return failed(g,"AI failed to deploy",s);
    if(scorers<2)return failed(g,"fewer than two teams scored");
    if(outposts>5&&!extraScored)return failed(g,"AI never captured an additional outpost");
    if(g.time!=1200||g.winner!=expected)return failed(g,"wrong winner or deadline");
    if(g.frontierHistory.size()!=240||g.frontierHistory.back()!=scores||g.frontierLeader!=expected||
       g.leadTick<1||(expected!=g.drawCode()&&g.clinchedTick<g.leadTick))
        return failed(g,"score history or lead timing");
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
        if(g.ticks!=endTick||g.winner!=g.drawCode())return failed(g,"draw failed");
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
        g.nav.load(map);
        Surface bank=map==MapId::Badlands?Surface::Salt:Surface::Reeds;
        if(std::count(g.nav.tiles.begin(),g.nav.tiles.end(),bank)<500)return failed(g,"missing biome");
        for(int count:{20,10,5}){
            auto settings=defaultMatches()[int(MatchMode::Frontier)];
            settings.outposts=count;
            g.reset(MatchMode::Frontier,settings);
            if(int(g.beacons.size())!=count)return failed(g,"stale layout on reset");
            auto& engineer=g.add(0,Engineer,g.nav.home(0));
            for(auto seam:g.seams){
                V p=seam;
                auto why=g.place(engineer,Mine,p,false);
                if(!why.empty()||dist(p,seam)>.01f)return failed(g,"blocked deposit");
            }
            for(const auto& beacon:g.beacons){
                V p=beacon.p;
                if(g.place(engineer,Turret,p,false)!="Leave the abandoned base clear")
                    return failed(g,"unprotected outpost");
            }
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
    bool expanded=argc==2&&string(argv[1])=="expanded";
    if(argc!=1&&!smoke&&!expanded){std::puts("Usage: frontier [smoke|expanded]");return 2;}
    if(!rules())return 1;
    if(smoke)return match(MapId::Badlands,4,false,Difficulty::Medium)?0:1;
    if(expanded){
        int total=0;
        for(int i=int(MapId::Serpent);i<mapCount;++i)if(battlefields[i].frontier)for(int players:{2,3,4}){
            if(!match(MapId(i),players,(i+players)%2==0,Difficulty::Medium,players==2?5:players==3?10:20))return 1;
            ++total;
        }
        std::printf("%d / %d expanded Frontier matches passed\n",total,total);
        return total?0:1;
    }
    for(auto map:{MapId::Badlands,MapId::Delta})for(int players:{2,3,4}){
        bool fixed=(map==MapId::Delta)!=(players==3);
        auto level=players==2?Difficulty::Hard:players==3?Difficulty::Easy:Difficulty::Medium;
        if(!match(map,players,fixed,level))return 1;
    }
    for(auto map:{MapId::Badlands,MapId::Delta}){
        if(!match(map,2,false,Difficulty::Medium,10))return 1;
        if(!match(map,4,true,Difficulty::Medium,20))return 1;
    }
    std::puts("10 / 10 Frontier matches passed");
    return 0;
}
