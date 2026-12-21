#include "game.h"
#include <chrono>
#include <cstdio>
#include <thread>

using namespace riven;
using Clock=std::chrono::steady_clock;

// Check real team accounting independently of the production scheduler.
static bool healthy(Game& g,int& hillOwner){
    // Recount the occupants after movement, departures, boarding and losses.
    // The owner scores when alone, when stronger or when the circle is empty.
    int scoring[2]{};
    for(auto& b:g.beacons){
        decltype(b.weight) observed{};
        for(auto& e:g.all)if(e.up()&&e.mobile()&&!e.plane()&&!e.reboot&&
            sq(b.p-e.p)<=Beacon::radius*Beacon::radius)
            observed[e.side]+=captureWeight(e.k,e.fixed);
        if(observed!=b.weight||b.contested!=bool(observed[0]&&observed[1])||
            !std::isfinite(b.claim)||fabsf(b.claim)>1||b.owner < -1||b.owner>1)return false;
        if(b.owner>=0){
            if((b.owner==0?b.claim:-b.claim)<=0)return false;
            if((!observed[0]&&!observed[1])||observed[b.owner]>observed[!b.owner]){
                ++scoring[b.owner];
                if(&b==&g.beacons[2])hillOwner=b.owner;
            }
        }
    }
    for(int s:{0,1}){
        int cap=0,load=0,units=0,reserved=0;
        float income=0;
        const auto& team=g.team[s];
        for(size_t i=0;i<team.satellites.size();++i)
            if(team.satellites[i].until>g.ticks)load+=satelliteSpecs[i].power;
        if(team.nuke.stage==NukeStage::Building&&!team.nuke.paused)reserved+=nukePower;
        for(auto& e:g.all)if(e.side==s){
            if(!std::isfinite(e.p.x+e.p.z+e.hp+e.shield)||e.p.x<0||e.p.x>=g.nav.W||
                e.p.z<0||e.p.z>=g.nav.H||e.hp<=0||e.shield<0||e.shield>e.shieldLimit()||e.queue.size()>30)return false;
            if(trainedUnit(e.k))++units;
            // A Mole can shut down an extractor or reactor. The building
            // stays connected and draws power throughout the outage.
            const bool disabled=e.disabledUntil>g.ticks;
            if(e.progress>=1){
                load+=e.upkeep();
                if(!disabled)cap+=e.output();
            }
            if(!disabled&&e.up()&&e.k==HQ)income+=2;
            if(!disabled&&e.up()&&e.k==Mine)income+=e.extraction()*g.mineBonus(s,e.wet);
            if(e.job==Job::Running){
                if(disabled||!e.up()||e.queue.empty()||e.built<0)return false;
                reserved+=e.queue.front().power();
            }
        }
        income=(income+scoring[s])*g.rate();
        if(team.held!=scoring[s]||team.income!=income||team.cap!=cap||
           team.load!=load||team.reserved!=reserved||team.units!=units){
            std::printf("Side %d actual/expected | held %d/%d | income %.3f/%.3f | cap %d/%d | load %d/%d | reserved %d/%d | units %d/%d\n",
                s,team.held,scoring[s],team.income,income,team.cap,cap,team.load,load,team.reserved,reserved,team.units,units);
            return false;
        }
        if(team.metal<0||!std::isfinite(team.metal)||team.points<0||!std::isfinite(team.points)||
            reserved>max(0,cap-load))return false;
    }
    return g.time>=Game::opening||(g.winner<0&&g.find(0,HQ)&&g.find(1,HQ));
}

struct Match {
    Game game;
    int peak=0,firstCapture=0;
    int hill[2]{},captures[2]{};
    bool trained[2]{},participated[2]{};
    void init(int map,int level,bool fixed,MatchMode mode){
        game.stationary=fixed;game.difficulty=Difficulty(level);
        game.nav.load(MapId(map));game.reset(mode);game.bots[0]=true;
    }
    bool objectives(int hillOwner){
        auto& g=game;
        if(g.mode==MatchMode::Hill&&hillOwner>=0)++hill[hillOwner];
        for(int s:{0,1}){
            auto& t=g.team[s];
            if(t.units>0)trained[s]=true;
            if(t.hillTicks!=hill[s])return false;
            if(g.mode==MatchMode::Hill&&g.beacons[2].weight[s])participated[s]=true;
            if(g.mode!=MatchMode::Flags){
                if(t.captures!=0)return false;
                continue;
            }
            auto& own=g.flags[s];auto& enemy=g.flags[!s];
            if(!std::isfinite(enemy.p.x+enemy.p.z))return false;
            if(enemy.carrier){
                auto* unit=g.get(enemy.carrier);
                if(!unit||unit->side!=s||!unit->up()||!trainedUnit(unit->k)||unit->plane()||
                    unit->type().domain==Sea||enemy.dropped||sq(enemy.p-unit->p)>0)return false;
                participated[s]=true;
            }else if(!enemy.dropped&&sq(enemy.p-enemy.home)>0)return false;
            // A return resets the stolen flag and requires the home flag to be present.
            if(t.captures!=captures[s]){
                if(t.captures!=captures[s]+1||own.carrier||own.dropped||enemy.carrier||enemy.dropped)return false;
                ++captures[s];
            }
        }
        return true;
    }
    bool tick(){
        if(game.winner>=0)return true;
        game.step();
        peak=max(peak,int(game.all.size()));
        if(!firstCapture&&(game.team[0].held||game.team[1].held))firstCapture=game.ticks;
        int hillOwner=-1;
        if(!healthy(game,hillOwner)||!objectives(hillOwner)){
            std::printf("Invariant failed on %s in %s at tick %d\n",game.nav.name(),modeName(game.mode),game.ticks);
            return false;
        }
        return true;
    }
    bool validResult(){
        auto& g=game;
        if(g.winner<0||g.time<600||!trained[0]||!trained[1])return false;
        if(!firstCapture&&g.mode!=MatchMode::Flags&&g.mode!=MatchMode::Siege)return false;
        if(g.mode==MatchMode::Classic)return true;
        auto winner=[](auto a,auto b){return a==b?2:a>b?0:1;};
        auto* a=g.find(0,HQ);auto* b=g.find(1,HQ);
        if(g.mode==MatchMode::Siege){
            if(g.time>900||(a&&b&&g.time!=900))return false;
            return g.winner==winner(a?a->hp:0.f,b?b->hp:0.f);
        }
        if(g.time!=600||g.ticks!=12000||!a||!b)return false;
        if(g.mode==MatchMode::Flags)return g.winner==winner(captures[0],captures[1]);
        if(g.mode==MatchMode::Hill)return g.winner==winner(hill[0],hill[1]);
        auto& x=g.team[0];auto& y=g.team[1];
        int expected=x.points==y.points?winner(x.held,y.held):winner(x.points,y.points);
        return g.blitz()&&g.result=="Blitz time limit"&&g.winner==expected;
    }
    bool report(){
        auto& g=game;
        bool ok=validResult();
        std::printf("%s | %s | %s | %s | %.2fs | peak %d | first beacon %.1fs | %d %s",
            g.nav.name(),levelName(g.difficulty),g.stationary?"Fixed":"Mech",modeName(g.mode),
            g.time,peak,firstCapture*dt,g.winner,g.result.c_str());
        if(g.mode==MatchMode::Flags)std::printf(" | captures %d-%d",captures[0],captures[1]);
        if(g.mode==MatchMode::Hill)std::printf(" | ticks %d-%d",hill[0],hill[1]);
        std::puts(ok?"":" | FAILED");
        std::fflush(stdout);
        return ok;
    }
};

int main(int argc,char** argv){
    if(argc==2&&string(argv[1])=="live"){
        // Three independent matches paced at the game's nominal 20 Hz.
        Match matches[3];
        for(int i=0;i<3;++i)matches[i].init(i,i,i==1,MatchMode::Blitz);
        auto start=Clock::now();
        for(int tick=1;tick<=12000;++tick){
            std::this_thread::sleep_until(start+std::chrono::milliseconds(tick*50));
            for(auto& m:matches)if(!m.tick())return 1;
            if(tick%1200==0){
                std::printf("%d min | live entities %zu %zu %zu\n",tick/1200,matches[0].game.all.size(),
                    matches[1].game.all.size(),matches[2].game.all.size());
                std::fflush(stdout);
            }
        }
        for(auto& m:matches)if(!m.report())return 1;
        return 0;
    }
    const struct {const char* key;MatchMode mode;} modes[]={
        {"classic",MatchMode::Classic},{"blitz",MatchMode::Blitz},{"flags",MatchMode::Flags},
        {"hill",MatchMode::Hill},{"siege",MatchMode::Siege}
    };
    const bool expanded=argc==2&&string(argv[1])=="expanded";
    int passed=0,total=0;
    for(auto [key,mode]:modes){
        if(!expanded&&argc>1&&(argc!=2||string(argv[1])!=key))continue;
        bool participated[2]{};
        for(int map=0;map<mapCount;++map)for(int level=0;level<3;++level)for(bool fixed:{false,true}){
            if(battlefields[map].frontier||(map>=int(MapId::Serpent))!=expanded)continue;
            if(expanded&&(level!=int(Difficulty::Medium)||fixed!=((map+int(mode))%2==0)))continue;
            Match m;m.init(map,level,fixed,mode);
            if(m.game.mode!=mode)return 1;
            while(m.game.winner<0&&m.game.time<1800)if(!m.tick())return 1;
            passed+=m.report();++total;
            for(int s:{0,1})if(m.participated[s])participated[s]=true;
        }
        // A side can lose without reaching the objective in one match, but
        // both bots should reach it somewhere in the series.
        if((mode==MatchMode::Flags||mode==MatchMode::Hill)&&(!participated[0]||!participated[1])){
            std::printf("%s objective never reached by side %d\n",modeName(mode),participated[0]?1:0);
            return 1;
        }
    }
    if(!total){
        std::puts("Usage: matches [classic|blitz|flags|hill|siege|live|expanded]");
        return 2;
    }
    std::printf("%d / %d full matches passed\n",passed,total);
    return passed==total?0:1;
}
