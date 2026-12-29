// Headless roster audit. Commanders are in memory, with no profile I/O.
#include "commander.h"
#include <cstdio>

using namespace riven;

int main(){
    struct Audit {
        std::array<int,MeshCount> made{},appeared{},lost{},defeats{},captures{};
        int landings=0;
        void record(const ArmyRecord& a){
            landings+=a.landings;
            for(int i=0;i<MeshCount;++i)if(trainedUnit(Kind(i))){
                made[i]+=a.trained[i];
                appeared[i]+=a.trained[i]>0;
                lost[i]+=a.lost[i];
                defeats[i]+=a.defeats[i];
                captures[i]+=a.captures[i];
            }
        }
    };
    Audit combined;
    int runs=0,armies=0;
    std::printf("Faction");
    for(int i=0;i<MeshCount;++i)if(trainedUnit(Kind(i)))std::printf(",%s",spec[i].name);
    std::printf(",Landings\n");
    auto report=[](const char* label,const std::array<int,MeshCount>& counts,int landings=-1){
        std::printf("%s",label);
        for(int i=0;i<MeshCount;++i)if(trainedUnit(Kind(i)))std::printf(",%d",counts[i]);
        if(landings>=0)std::printf(",%d",landings);
        else std::printf(",");
        std::printf("\n");
        std::fflush(stdout);
    };
    for(int faction=1;faction<=factionCount;++faction){
        Commander c;
        c.faction=faction;
        Audit leader;
        for(auto mode:{MatchMode::Blitz,MatchMode::Hill,MatchMode::Frontier}){
            Game g;
            g.difficulty=mode==MatchMode::Blitz?Difficulty::Medium:Difficulty::Hard;
            g.players=mode==MatchMode::Frontier?3:2;
            g.nav.load(mode==MatchMode::Blitz?MapId::Sound:mode==MatchMode::Hill?MapId::Copper:MapId::Badlands);
            g.reset(mode);
            g.bots[0]=true;
            c.deploy(g);
            g.career.rival=mode==MatchMode::Blitz?Vale:mode==MatchMode::Hill?Orin:Ibis;
            int limit=g.rules.minutes*60*ticksPerSecond;
            for(int i=0;i<limit&&g.winner<0;++i)g.step();
            if(g.winner<0||g.time<600||!g.completeRecords){
                std::fprintf(stderr,"Incomplete run on %s at %.1fs\n",g.nav.name(),g.time);
                return 1;
            }
            leader.record(g.armies[0]);
            for(int side=0;side<g.players;++side){
                combined.record(g.armies[side]);
                ++armies;
            }
            ++runs;
        }
        report(factions[faction].name,leader.made,leader.landings);
    }
    report("All sides",combined.made,combined.landings);
    report("Armies using each unit",combined.appeared);
    report("Losses",combined.lost);
    report("Defeats",combined.defeats);
    report("Capture contributions",combined.captures);
    std::printf("%d matches and %d controlled armies\n",runs,armies);
    for(int i=0;i<MeshCount;++i)if(trainedUnit(Kind(i))&&!combined.made[i]){
        std::fprintf(stderr,"No deployment for %s\n",spec[i].name);
        return 1;
    }
}
