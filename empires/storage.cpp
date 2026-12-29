#include "world.h"
#ifdef _WIN32
#include <windows.h>
#else
#include <cstdio>
#endif
#include <bitset>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
namespace empire {
namespace {
// Bound even an Epic map with mixed stacks and four full, escaped journals.
constexpr std::size_t maxSaveBytes=8*1024*1024;
// Versions 2-10 include all padding up to 47 by 31, including in tile IDs.
// Version 1 had only Classic records. Versions 11+ write only playable rows
// and uses their actual width for references, independent of memory layout.
constexpr int oldCols=47,oldRows=31;
int storedTile(const World& w,int i){
    if(i==-1)return -1;
    return w.inside(i)?(i/Cols)*w.cols+i%Cols:-2;
}
bool restoreTile(const World& w,int stride,int& i){
    if(i==-1)return true;
    if(i<0||i/stride>=w.rows||i%stride>=w.cols)return false;
    i=(i/stride)*Cols+i%stride;
    return true;
}
// Preserve the 1.7 wire positions, including the two civilians at 5 and 6.
// Only changed hexes carry the v9 extension. No mask depends on Units.
constexpr int oldUnits=7,oldTroops=5;
constexpr int shipBit=1<<12, aircraftBit=1<<13, extraBit=1<<14, wallBit=1<<15, warBit=1<<16, culturalBit=1<<17;
constexpr int progressBit=1<<2; // Nation flags. No extension for a nation with no outcome progress.
constexpr int currentKind(int n){return n<5?n:n==5?int(Worker):n==6?int(Settler):n-2;}
constexpr int storedKind(int n){return n<5?n:n==Worker?5:n==Settler?6:n+2;}
static int extensionFlags(const Tile& t){
    int flags=0;
    for(int k=oldTroops;k<Worker;++k)
        if(t.specialists[k-1]||t.graduates[k]||t.moved[k]||t.movedGrads[k]||t.held[k])flags|=1<<k;
    if(t.vessel!=PatrolBoat||t.submerged||t.mine!=-1||t.mineParent!=-1)flags|=1;
    if(t.reactions||t.reload||t.trail||t.raid||t.supplied||t.aaSpent||t.jammed||t.radarBoost||t.surveyed)flags|=2;
    for(int k=0;k<6;++k)if(t.planes[k]||t.planesUsed[k])flags|=4;
    return flags;
}
static void writeExtra(std::ostream& s,const World& w,const Tile& t,int flags){
    s<<' '<<flags;
    for(int k=oldTroops;k<Worker;++k)if(flags&(1<<k))
        s<<' '<<t.specialists[k-1]<<' '<<t.graduates[k]<<' '<<t.moved[k]<<' '<<t.movedGrads[k]<<' '<<t.held[k];
    if(flags&1){
        s<<' '<<t.vessel<<' '<<t.submerged<<' '<<t.mine<<' '<<storedTile(w,t.mineParent);
        if(t.vessel==Transport){
            s<<' '<<t.cargoRank<<' '<<t.cargoTraits;
            for(int k=0;k<Worker;++k)s<<' '<<t.cargo[k]<<' '<<t.cargoGrads[k];
        }
        if(t.vessel==Carrier)s<<' '<<t.deckFighters<<' '<<t.deckTorpedoes<<' '<<t.usedDeckFighters<<' '<<t.usedDeckTorpedoes;
    }
    if(flags&2)s<<' '<<t.reactions<<' '<<t.reload<<' '<<t.trail<<' '<<t.raid<<' '<<t.supplied<<' '<<t.aaSpent<<' '<<t.jammed<<' '<<t.radarBoost<<' '<<t.surveyed;
    if(flags&4)for(int k=0;k<6;++k)s<<' '<<t.planes[k]<<' '<<t.planesUsed[k];
}
static bool readExtra(std::istream& s,const World& w,int stride,Tile& t,int rankLimit){
    int flags=0;
    if(!(s>>flags)||flags<1||flags>=(1<<Worker)||(flags&24))return false;
    auto within=[](int n,int hi){return n>=0&&n<=hi;};
    for(int k=oldTroops;k<Worker;++k)if(flags&(1<<k)){
        int& n=t.specialists[k-1];int& g=t.graduates[k];int& m=t.moved[k];int& mg=t.movedGrads[k];int& h=t.held[k];
        if(!(s>>n>>g>>m>>mg>>h)||!within(n,t.army)||!n||!within(g,n)||!within(m,n)||!within(mg,m)||
            mg>g||g-mg>n-m||!within(h,n-m)||((m||h)&&t.side()!=w.active))return false;
    }
    if(flags&1){
        if(!(s>>t.vessel>>t.submerged>>t.mine>>t.mineParent)||!isShip(t.vessel)||t.terrain!=6||
           (t.submerged&&t.vessel!=Submarine)||t.mine<-1||t.mine>=w.players||!restoreTile(w,stride,t.mineParent)||
           (t.mine<0?t.mineParent!=-1:!w.inside(t.mineParent)))return false;
        if(t.vessel==Transport){
            if(!(s>>t.cargoRank>>t.cargoTraits)||!within(t.cargoRank,rankLimit)||!within(t.cargoTraits,7)||
                int(std::bitset<3>(t.cargoTraits).count())>t.cargoRank)return false;
            int n=0;
            for(int k=0;k<Worker;++k){
                if(!(s>>t.cargo[k]>>t.cargoGrads[k])||!within(t.cargo[k],3-n)||!within(t.cargoGrads[k],t.cargo[k]))return false;
                n+=t.cargo[k];
            }
        }
        if(t.vessel==Carrier){
            if(!(s>>t.deckFighters>>t.deckTorpedoes>>t.usedDeckFighters>>t.usedDeckTorpedoes)||
               !within(t.deckFighters,2)||!within(t.deckTorpedoes,2-t.deckFighters)||
               !within(t.usedDeckFighters,t.deckFighters)||!within(t.usedDeckTorpedoes,t.deckTorpedoes))return false;
        }
    }
    if(flags&2){
        if(!(s>>t.reactions>>t.reload>>t.trail>>t.raid>>t.supplied>>t.aaSpent>>t.jammed>>t.radarBoost>>t.surveyed)||
           (t.reactions&~((1<<Spear)|(1<<ShieldGuard)|(1<<Rifle)|(1<<AntiTank)))||
           !within(t.reload,2)||!within(t.raid,1)||!within(t.radarBoost,2)||!within(t.surveyed,15))return false;
    }
    if(flags&4){
        if(!t.pop||t.owner<0)return false;
        int room=utilityBays(t);
        for(int k=0;k<6;++k){
            if(!(s>>t.planes[k]>>t.planesUsed[k])||!within(t.planes[k],room)||!within(t.planesUsed[k],t.planes[k]))return false;
            room-=t.planes[k];
        }
    }
    return troops(t,Infantry)>=0;
}
std::string serialize(const World& w){
    std::ostringstream s;
    s<<w.seed<<' '<<w.climate<<' '<<w.players<<' '<<w.humans<<' '<<w.difficulty<<' '<<w.round<<' '<<w.active<<' '<<w.ap<<' '<<w.winner<<' '<<w.ending<<' '<<w.teams<<' '<<w.first<<' '<<w.rng<<' '<<w.cols<<' '<<w.rows<<'\n';
    // Imported campaigns keep their original seats and established diplomacy.
    // A new campaign remembers actual origins even if the generator changes.
    if(w.uncharted){
        s<<"UNCHARTED";
        for(int origin:w.origins)s<<' '<<storedTile(w,origin);
        for(int known:w.contacts)s<<' '<<known;
        s<<'\n';
    }
    for(auto& c:w.civ){
        s<<c.money<<' '<<c.ore<<' '<<c.culture<<' '<<c.favor<<' '<<c.research<<' '<<c.studied<<' '<<c.tech<<' '<<c.govt<<' '<<c.faith<<' '<<c.tax<<' '<<c.stage<<' '<<c.era<<' '<<c.focus;
        for(int topic:c.researchQueue)s<<' '<<topic;
        // Keep the original officers flag in bit 0. Bit 1 is mobilization from v12.
        int flags=int(c.officers)|(int(c.mobilized)<<1);
        if(c.prosperityTurns||c.influenceTurns||c.concordTurns||c.voyage)flags|=progressBit;
        s<<' '<<flags<<' '<<c.lostRound<<' '<<c.lostTo<<' '<<storedTile(w,c.lostCity);
        if(flags&progressBit)s<<' '<<c.prosperityTurns<<' '<<c.influenceTurns<<' '<<c.concordTurns<<' '<<c.voyage;
        s<<'\n';
    }
    // Peace lasts at most eight rounds. v13 records who proposed it in bit four.
    for(auto& row:w.links)for(auto& l:row)s<<l.trade<<' '<<(l.peace|(l.brokered?16:0))<<' '<<l.embargo<<' '<<l.intel<<' '<<l.opinion<<' '<<l.offer<<' '<<l.war<<' '<<l.warStart<<' '<<l.open<<'\n';
    for(int y=0;y<w.rows;++y)for(int x=0;x<w.cols;++x){
        const auto& t=w.tiles[y*Cols+x];
        s<<t.terrain<<' '<<t.resource<<' '<<t.owner<<' '<<t.army<<' '<<t.pop<<' '<<t.governor<<' '<<t.jobs<<' '<<t.mined<<' '<<t.food<<' '<<t.works<<' '<<t.project<<' '<<t.built<<' '<<t.loyalty<<' '<<t.name<<' '<<t.damage<<' '<<t.veteran<<' '<<t.seen<<' '<<t.disaster<<' '<<t.influence<<' '<<t.pressure;
        for(int k=0;k<4;++k)s<<' '<<t.specialists[k];
        s<<' '<<t.workers<<' '<<t.improvement<<' '<<t.settlers<<' '<<storedKind(t.ready)<<' '<<t.paved<<' '<<t.camp;
        for(int p:t.pending)s<<' '<<p;
        // High bits mark training, fleets, aircraft, sieges, wartime jobs and cultural claims.
        // The low bits retain the v7 turn order layout.
        int flags=extensionFlags(t),mask=flags?extraBit:0;
        for(int k=0;k<oldUnits;++k)if(t.moved[currentKind(k)]||t.held[currentKind(k)])mask|=1<<k;
        for(int k=0;k<oldTroops;++k)if(t.graduates[k]||t.movedGrads[k])mask|=1<<(oldUnits+k);
        if(t.ship!=-1||t.hull||t.sailed)mask|=shipBit;
        if(t.fighters||t.bombers||t.fightersUsed||t.bombersUsed||t.intercepted)mask|=aircraftBit;
        if(t.wallLoss||t.wallHit)mask|=wallBit;
        if(t.warProject||t.warWorks)mask|=warBit;
        if(t.cultural)mask|=culturalBit;
        s<<' '<<mask;
        if(flags)writeExtra(s,w,t,flags);
        for(int k=0;k<oldUnits;++k)if(mask&(1<<k))s<<' '<<t.moved[currentKind(k)]<<' '<<t.held[currentKind(k)];
        for(int k=0;k<oldTroops;++k)if(mask&(1<<(oldUnits+k)))s<<' '<<t.graduates[k]<<' '<<t.movedGrads[k];
        if(mask&shipBit)s<<' '<<t.ship<<' '<<t.hull<<' '<<t.sailed;
        if(mask&aircraftBit)s<<' '<<t.fighters<<' '<<t.bombers<<' '<<t.fightersUsed<<' '<<t.bombersUsed<<' '<<t.intercepted;
        if(mask&wallBit)s<<' '<<t.wallLoss<<' '<<t.wallHit;
        if(mask&warBit)s<<' '<<t.warProject<<' '<<t.warWorks;
        s<<' '<<t.autoWorkers<<' '<<t.guard;
        // Keep each worker's usage in order: moved, then held, then ready.
        for(int i=0;i<t.workers&&i<int(t.builds.size());++i)s<<' '<<t.builds[i];
        s<<' '<<storedTile(w,t.district)<<' '<<t.fortified<<' '<<t.traits<<' '<<t.exploring<<' '<<t.chartBlocks<<' '<<t.chartGuards<<'\n';
    }
    for(auto& entries:w.log){
        s<<entries.size()<<'\n';
        for(auto& text:entries)s<<std::quoted(text)<<'\n';
    }
    return s.str();
}
uint32_t checksum(const std::string& body){
    uint32_t h=2166136261u;
    for(unsigned char c:body)h=(h^c)*16777619u;
    return h;
}
bool valid(std::istream& s,World& w,int version){
    const bool legacy=version==1;
    const int lastProject=legacy?Colony:version<4?Workers:version<7?WarCollege:version==7?Factory:version==8?Bombers:Projects-1;
    // Buildings occupy Farm through Grid, then WarCollege up to the first ship.
    const int buildingEnd=version<4?WarCollege:version<8?lastProject+1:PatrolBoat;
    const uint64_t cityBuildings=buildingBit(buildingEnd)-buildingBit(WarCollege);
    const uint64_t buildings=(buildingBit(Army)-buildingBit(Farm))|cityBuildings;
    const int orderBits=(1<<oldUnits)-1;
    const int allowedMask=version>=13?2*culturalBit-1:version>=12?2*warBit-1:version>=9?2*extraBit-1:version>=8?2*aircraftBit-1:orderBits;
    const int rankLimit=version>=12?maxVeteranRank:3;
    auto in=[](int n,int hi,int lo=0){return n>=lo&&n<=hi;};
    if(!(s>>w.seed>>w.climate>>w.players>>w.humans>>w.difficulty>>w.round>>w.active>>w.ap>>w.winner>>w.ending>>w.teams>>w.first>>w.rng)||
       w.seed<=0||!w.rng||!in(w.climate,2)||!in(w.players,4,2)||!in(w.humans,w.players,1)||!in(w.difficulty,2)||!in(w.round,Limit,1)||
       !in(w.active,w.players-1)||!in(w.first,w.players-1)||!in(w.ap,6)||(w.teams&&w.players!=4))return false;
    if(w.ending==Draw){
        if(version<13||w.winner!=w.players||w.round!=Limit)return false;
    }else if(!in(w.winner,w.players-1,-1)||!in(w.ending,Legacy,-1)||((w.ending<0)!=(w.winner<0)))return false;
    if(!legacy){
        if(!(s>>w.cols>>w.rows))return false;
        bool layout=false;
        for(int n=0;n<(version<11?3:MapSizes);++n)layout|=w.cols==widths[n]&&w.rows==heights[n];
        if(!layout)return false;
    }
    const bool padded=version>=2&&version<=10;
    const int stride=padded?oldCols:w.cols;
    const int rows=padded?oldRows:w.rows;
    // The next field in a legacy body is a numeric treasury.
    if(version>=14&&(s>>std::ws).peek()=='U'){
        std::string tag;
        if(!(s>>tag)||tag!="UNCHARTED")return false;
        w.uncharted=true;
        for(int a=0;a<Players;++a){
            auto& origin=w.origins[a];
            if(!(s>>origin)||!restoreTile(w,stride,origin)||origin<0)return false;
            for(int b=0;b<a;++b)if(origin==w.origins[b])return false;
        }
        for(int a=0;a<Players;++a){
            auto& known=w.contacts[a];
            if(!(s>>known)||!in(known,a<w.players?(1<<w.players)-1:0))return false;
            for(int b=0;b<=a;++b){
                const bool contact=(known&(1<<b))!=0;
                if(contact&&w.ally(a,b))return false;
                if(contact!=bool(w.contacts[b]&(1<<a)))return false;
            }
        }
    }
    for(auto& c:w.civ){
        if(!(s>>c.money>>c.ore>>c.culture>>c.favor>>c.research>>c.studied>>c.tech>>c.govt>>c.faith>>c.tax>>c.stage>>c.era>>c.focus)||
           !in(c.money,10000000)||!in(c.ore,1000000)||!in(c.culture,1000000)||!in(c.favor,100000)||!in(c.research,TechCount-1,-1)||
           !in(c.studied,1000000)||!in(c.tech,(1<<TechCount)-1)||!in(c.govt,3)||!in(c.faith,3)||!in(c.tax,2)||!in(c.stage,3)||!in(c.era,5)||!in(c.focus,5))return false;
        // Preserve completed campaigns, but redirect an old Discovery strategy toward colonization.
        if(c.focus==Science)c.focus=Space;
        // Earlier saves have only an active topic. Keep the default empty queue.
        if(version>=4){
            for(int& topic:c.researchQueue)if(!(s>>topic)||!in(topic,TechCount-1,-1))return false;
            int flags;
            if(!validResearch(c)||!(s>>flags)||!in(flags,version>=13?7:version>=12?3:1))return false;
            c.officers=(flags&1)!=0;
            c.mobilized=(flags&2)!=0;
            if(c.officers&&!c.knows(Writing))return false;
            if(version>=6&&(!(s>>c.lostRound>>c.lostTo>>c.lostCity)||!in(c.lostRound,w.round)||!restoreTile(w,stride,c.lostCity)))return false;
            if(flags&progressBit){
                if(!(s>>c.prosperityTurns>>c.influenceTurns>>c.concordTurns>>c.voyage)||
                   !in(c.prosperityTurns,sustainTurns)||!in(c.influenceTurns,sustainTurns)||
                   !in(c.concordTurns,concordTarget(w))||!in(c.voyage,c.stage==3?voyageDistance:0))return false;
                if((w.winner<0||w.ending==Draw)&&(c.prosperityTurns==sustainTurns||
                   c.influenceTurns==sustainTurns||c.concordTurns==concordTarget(w)||c.voyage==voyageDistance))return false;
            }
        }
    }
    for(auto& row:w.links)for(auto& l:row){
        if(!(s>>l.trade>>l.peace>>l.embargo>>l.intel>>l.opinion>>l.offer)||!in(l.trade,10)||!in(l.peace,version>=13?24:8)||!in(l.embargo,6)||!in(l.intel,4)||!in(l.opinion,50,-50)||!in(l.offer,version>=7?3:2))return false;
        l.brokered=(l.peace&16)!=0;l.peace&=15;
        if(!in(l.peace,8,l.brokered?1:0))return false;
        if(version>=4&&(!(s>>l.war>>l.warStart)||(l.war?!in(l.warStart,w.round,1):l.warStart!=0)))return false;
        // Existing routes grant no border access when imported.
        if(version>=7&&(!(s>>l.open)||!in(l.open,l.trade)))return false;
    }
    for(int a=0;a<Players;++a)for(int b=0;b<Players;++b){
        const auto& treaty=w.links[a][b];
        if(w.uncharted&&!w.met(a,b)&&(treaty.war||treaty.offer||treaty.trade||treaty.open||
           treaty.peace||treaty.embargo||treaty.intel))return false;
        if(treaty.brokered&&(a>=w.players||b>=w.players||w.ally(a,b)||w.links[b][a].brokered||
                            w.links[b][a].peace!=treaty.peace))return false;
        if(treaty.war&&(a>=w.players||b>=w.players||w.ally(a,b)||!w.links[b][a].war||treaty.warStart!=w.links[b][a].warStart||
                        treaty.trade||treaty.peace||treaty.offer==1))return false;
        if(treaty.open||treaty.offer==3){
            const auto& reverse=w.links[b][a];
            if(a>=w.players||b>=w.players||w.ally(a,b)||treaty.war||treaty.embargo||reverse.embargo||
               treaty.open!=reverse.open||(treaty.open&&treaty.offer==3))return false;
        }
    }
    std::array<bool,Players> hasCamp{};
    for(int i=0;i<N;++i){
        auto& t=w.tiles[i];
        if(i%Cols>=stride||i/Cols>=rows){t.terrain=6;continue;}
        if(!(s>>t.terrain>>t.resource>>t.owner>>t.army>>t.pop>>t.governor>>t.jobs>>t.mined>>t.food>>t.works>>t.project>>t.built>>t.loyalty>>t.name>>t.damage>>t.veteran>>t.seen>>t.disaster>>t.influence>>t.pressure)||
           !in(t.terrain,6)||!in(t.resource,version>=10?DuneOasis:4)||!in(t.owner,w.players-1,-1)||!in(t.army,99)||!in(t.pop,12)||!in(t.jobs,4)||!in(t.mined,42)||!in(t.food,10000)||!in(t.works,workCost(w,Colony))||
           (t.resource>=DuneGold&&t.terrain!=3)||(t.resource==DuneGold&&t.mined>=42)||(t.resource==DuneOasis&&t.mined)||
           !in(t.project,lastProject)||(t.built&~buildings)||((t.built&cityBuildings)&&!t.pop)||
           (t.has(WarCollege)&&(!t.pop||t.owner<0||!w.civ[t.owner].officers))||
           !in(t.loyalty,100)||!in(t.name,100000)||!in(t.damage,3)||!in(t.veteran,rankLimit)||
           !in(t.seen,4095)||!in(t.disaster,3)||!in(t.influence,200)||!in(t.pressure,w.players-1,-1)||
           (t.terrain==6&&(t.pop||t.army||(t.owner>=0&&(version<4||!w.inside(i)))))||
           (t.project>=Station&&t.project<=Colony&&(t.owner<0||w.civ[t.owner].stage!=t.project-Station)))return false;
        // Earlier buildings could stand alone. Keep those layouts and yields
        // intact, including when the imported campaign is saved again.
        if(version>=8&&t.built)for(int p=Factory+1;p<PatrolBoat;++p)if(t.has(p)){
            const int previous=projectPrerequisite(p);
            if(previous!=Idle&&!t.has(previous))return false;
        }
        if(!legacy){
            for(int k=0;k<4;++k)if(!(s>>t.specialists[k])||!in(t.specialists[k],t.army))return false;
            if(!(s>>t.workers>>t.improvement)||!in(t.workers,6)||!in(t.improvement,version>=10?SolarFarm:version>=4?Fishery:Road))return false;
            if((t.improvement==TradingPost||t.improvement==SolarFarm)&&t.terrain!=3)return false;
            if(version>=4&&(!(s>>t.settlers)||!in(t.settlers,6)))return false;
            if(!(s>>t.ready)||!in(t.ready,version<4?5:version<9?6:Units-1,-1))return false;
            t.ready=currentKind(t.ready);
            if((t.ready>=0&&!t.pop)||
                troops(t,Infantry)<0||(t.improvement&&t.pop)||
                (t.terrain==6&&(t.workers||t.settlers||(t.improvement&&t.improvement!=Fishery)))||
                (t.improvement==Fishery&&(t.terrain!=6||t.owner<0))||
                (!w.inside(i)&&t.terrain!=6))return false;
            // Earlier campaigns only had standalone roads. A second road
            // flag is valid exclusively on fields with an economic project.
            if(version>=3){
                if(!(s>>t.paved>>t.camp)||!in(t.camp,w.players-1,-1))return false;
                for(auto& p:t.pending)if(!(s>>p)||!in(p,lastProject))return false;
                if(t.paved&&(t.improvement==NoWork||t.improvement==Road||t.improvement==Fishery))return false;
                if(t.camp>=0){
                    if(t.owner!=-1||t.pop||t.terrain==6||(!t.army&&!t.workers&&!t.settlers)||(version==3&&t.workers))return false;
                    hasCamp[t.camp]=true;
                }
            }
            // A revolt could strand civilian workers in an independent city in
            // earlier campaigns. They have no nation to give them orders.
            if(version<4&&t.workers&&t.side()<0){
                t.workers=0;
                if(t.ready==Worker)t.ready=-1;
            }
            // Earlier saves lack per-unit movement. Those units start ready.
            if(version>=4){
                int mask;
                if(!(s>>mask)||!in(mask,allowedMask)||((mask&orderBits)&&t.side()!=w.active))return false;
                t.cultural=(mask&culturalBit)!=0;
                if(t.cultural&&t.owner<0)return false;
                if((mask&extraBit)&&(!w.inside(i)||!readExtra(s,w,stride,t,rankLimit)))return false;
                if(t.vessel!=PatrolBoat&&!(mask&shipBit))return false;
                for(int id=0;id<oldUnits;++id)if(mask&(1<<id)){
                    const int k=currentKind(id);
                    const int n=troops(t,k);
                    if(!(s>>t.moved[k]>>t.held[k])||!in(t.moved[k],n)||
                       !in(t.held[k],n-t.moved[k])||(!t.moved[k]&&!t.held[k]))return false;
                }
                for(int k=0;k<oldTroops;++k)if(mask&(1<<(oldUnits+k))){
                    const int n=troops(t,k);
                    int& trained=t.graduates[k];
                    int& moved=t.movedGrads[k];
                    if(!(s>>trained>>moved)||!in(trained,n,1)||!in(moved,trained)||
                       moved>t.moved[k]||trained-moved>n-t.moved[k])return false;
                }
                // A vessel may be visiting another nation's coastal district.
                if(mask&shipBit){
                    if(!(s>>t.ship>>t.hull>>t.sailed)||!w.inside(i)||t.terrain!=6||
                       !in(t.ship,w.players-1)||!in(t.hull,hullMax(t.vessel),1)||(t.sailed&&t.ship!=w.active))return false;
                }
                if(mask&aircraftBit){
                    const int slots=hangarCapacity(t);
                    // Interception can occur during an opposing turn.
                    if(!(s>>t.fighters>>t.bombers>>t.fightersUsed>>t.bombersUsed>>t.intercepted)||
                       (!t.pop&&t.vessel!=Carrier)||(!t.fighters&&!t.bombers&&!t.deckFighters)||!in(t.fighters,slots)||!in(t.bombers,slots)||
                       !in(t.fightersUsed,t.fighters)||!in(t.bombersUsed,t.bombers)||
                       ((t.fightersUsed||t.bombersUsed)&&t.owner!=w.active)||(t.intercepted&&!t.fighters&&!t.deckFighters))return false;
                }
                // Older cities start with intact walls. A final breach must
                // retain its response window even when no layers remain.
                if(mask&wallBit){
                    if(!t.pop||!(s>>t.wallLoss>>t.wallHit)||!in(t.wallLoss,wallTier(t),1))return false;
                }
                // A paused military job survives demobilization independently of the normal queue.
                if(mask&warBit){
                    if(!t.pop||t.owner<0||!(s>>t.warProject>>t.warWorks)||!in(t.warProject,Projects-1,1)||
                       !in(trainedKind(t.warProject),Worker-1)||!in(t.warWorks,workCost(w,t.warProject)))return false;
                }
                // City policy persists across turns for every seat.
                if(!(s>>t.autoWorkers)||(t.autoWorkers&&(!t.pop||t.owner<0)))return false;
                if(!(s>>t.guard)||!in(t.guard,10)||(t.guard&&(!t.army||t.side()<0)))return false;
                if((t.workers||t.settlers)&&t.side()<0)return false;
                for(int j=0;j<t.workers;++j)
                    if(!(s>>t.builds[j])||!in(t.builds[j],t.side()==w.active?3:0))return false;
                if(!(s>>t.district>>t.fortified)||!restoreTile(w,stride,t.district)||!in(t.fortified,(1<<Worker)-1))return false;
                // Older veterans keep their ranks and start with all choices unspent.
                if(!(s>>t.traits)||!in(t.traits,7)||(t.traits&&(!t.army||t.side()<0))||
                   std::bitset<3>(t.traits).count()>std::size_t(t.veteran))return false;
                if(version>=5){
                    if(!(s>>t.exploring)||!in(t.exploring,(1<<Worker)-1))return false;
                    if(!(s>>t.chartBlocks>>t.chartGuards)||!in(t.chartBlocks,(1<<w.players)-1)||
                       (t.chartBlocks&~t.seen)||(t.chartGuards&~t.chartBlocks))return false;
                    if(t.exploring&&(t.side()<0||!w.human(t.side())||(t.exploring&t.fortified)||
                       (t.exploring&~militaryMask(t,-1))))return false;
                    for(int k=0;k<Worker;++k)if((t.exploring&(1<<k))&&t.held[k])return false;
                }
                // Padding stays neutral. Each owned fishing ground belongs to a city.
                if(t.terrain==6&&t.owner>=0&&t.district<0)return false;
                // Fortification survives handoff but never outlives the garrison.
                for(int k=Infantry;k<Worker;++k)
                    if((t.fortified&(1<<k))&&(t.side()<0||!troops(t,k)))return false;
            }
        }
    }
    for(const auto& t:w.tiles){
        if(t.ready>=0&&!troops(t,t.ready))return false;
        if(t.mine>=0&&(w.tiles[t.mineParent].vessel!=Minelayer||w.tiles[t.mineParent].ship!=t.mine))return false;
    }
    for(int side=0;side<Players;++side){
        const auto& c=w.civ[side];
        for(int other=0;other<w.players;++other){
            const auto& link=w.links[side][other];
            if((link.open||link.offer==3)&&(!towns(w,side)||!towns(w,other)))return false;
        }
        if(!c.lostRound){
            if(c.lostCity!=-1||c.lostTo!=-1)return false;
        }else if(side>=w.players||!in(c.lostTo,w.players-1)||w.ally(side,c.lostTo)||
                 !w.inside(c.lostCity)||!w.tiles[c.lostCity].pop||towns(w,side))return false;
    }
    // The assigned city can follow its district in map order.
    if(version>=4)for(const auto& t:w.tiles)if(t.district>=0){
        if(t.owner<0||t.pop||!w.inside(t.district))return false;
        const auto& city=w.tiles[t.district];
        if(!city.pop||city.owner!=t.owner)return false;
    }
    // Check coastal sites and nation-wide space reservations only once
    // neighboring terrain and all city queues are available.
    if(version>=3&&!validProduction(w))return false;
    // A camp may precede its nation's last city in tile order. Independent
    // garrisons, including rebel cities, have no camp affiliation.
    for(int side=0;side<w.players;++side)if(hasCamp[side]&&!towns(w,side))return false;
    // Old garrisons become infantry. Give each surviving capital a field worker.
    if(legacy)for(int side=0;side<w.players;++side){
        int home=capital(w,side);if(home>=0)w.tiles[home].workers=1;
    }
    for(auto& row:w.log){
        int n=0;if(!(s>>n)||!in(n,48))return false;
        row.resize(n);for(auto& line:row)if(!(s>>std::quoted(line))||line.size()>400)return false;
    }
    if(!(s>>std::ws).eof())return false;
    // At the round limit, rotation can return to an eliminated first seat.
    if(w.ending==Draw){
        for(int side=0;side<w.players;++side)if(towns(w,side))return true;
        return false;
    }
    return towns(w,w.winner>=0?w.winner:w.active)>0;
}
}
bool save(const World& w,const std::wstring& path){
    if(w.cols<1||w.cols>Cols||w.rows<1||w.rows>Rows||w.tiles.size()!=N)return false;
    auto body=serialize(w);auto tmp=path+L".writing";
    auto header="EMPIRES-14 "+std::to_string(checksum(body))+'\n';
    if(header.size()+body.size()>maxSaveBytes)return false;
    std::ofstream out(std::filesystem::path(tmp),std::ios::binary);
    out<<header<<body;
    out.close();
    if(!out.good())return false;
#ifdef _WIN32
    return MoveFileExW(tmp.c_str(),path.c_str(),MOVEFILE_WRITE_THROUGH|MOVEFILE_REPLACE_EXISTING);
#else
    // Both files are siblings in the Android application's private directory.
    return std::rename(std::filesystem::path(tmp).c_str(),std::filesystem::path(path).c_str())==0;
#endif
}
bool load(World& target,const std::wstring& path){
    std::ifstream file(std::filesystem::path(path),std::ios::binary|std::ios::ate);
    const std::streamoff size=file.tellg();
    if(!file||size<16||size>std::streamoff(maxSaveBytes))return false;
    file.seekg(0);
    std::string label;uint32_t key=0;
    if(!(file>>label>>key)||file.get()!='\n')return false;
    int version=0;
    if(label=="EMPIRES-14")version=14;
    else if(label=="EMPIRES-13")version=13;
    else if(label=="EMPIRES-12")version=12;
    else if(label=="EMPIRES-11")version=11;
    else if(label=="EMPIRES-10")version=10;
    else if(label.size()==9&&label.compare(0,8,"EMPIRES-")==0&&label[8]>='1'&&label[8]<='9')version=label[8]-'0';
    else return false;
    const std::streamoff offset=file.tellg();
    if(offset<0||offset>=size)return false;
    std::string body(static_cast<std::size_t>(size-offset),'\0');
    if(!file.read(body.data(),size-offset)||file.peek()!=std::char_traits<char>::eof()||checksum(body)!=key)return false;
    World w;std::istringstream input(body);
    if(!valid(input,w,version))return false;
    if(version<5)sight(w); // Recompute the extra ring for occupied highlands.
    target=std::move(w);return true;
}
}
