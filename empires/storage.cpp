#include "world.h"
#include <windows.h>
#include <bitset>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
namespace empire {
namespace {
// Bound even a Vast map with mixed stacks and four full, escaped journals.
constexpr std::size_t maxSaveBytes=384*1024;
constexpr int shipBit=1<<(Units+Worker);
constexpr int aircraftBit=shipBit<<1;
std::string serialize(const World& w){
    std::ostringstream s;
    s<<w.seed<<' '<<w.climate<<' '<<w.players<<' '<<w.humans<<' '<<w.difficulty<<' '<<w.round<<' '<<w.active<<' '<<w.ap<<' '<<w.winner<<' '<<w.ending<<' '<<w.teams<<' '<<w.first<<' '<<w.rng<<' '<<w.cols<<' '<<w.rows<<'\n';
    for(auto& c:w.civ){
        s<<c.money<<' '<<c.ore<<' '<<c.culture<<' '<<c.favor<<' '<<c.research<<' '<<c.studied<<' '<<c.tech<<' '<<c.govt<<' '<<c.faith<<' '<<c.tax<<' '<<c.stage<<' '<<c.era<<' '<<c.focus;
        for(int topic:c.researchQueue)s<<' '<<topic;
        s<<' '<<c.officers<<' '<<c.lostRound<<' '<<c.lostTo<<' '<<c.lostCity<<'\n';
    }
    for(auto& row:w.links)for(auto& l:row)s<<l.trade<<' '<<l.peace<<' '<<l.embargo<<' '<<l.intel<<' '<<l.opinion<<' '<<l.offer<<' '<<l.war<<' '<<l.warStart<<' '<<l.open<<'\n';
    for(auto& t:w.tiles){
        s<<t.terrain<<' '<<t.resource<<' '<<t.owner<<' '<<t.army<<' '<<t.pop<<' '<<t.governor<<' '<<t.jobs<<' '<<t.mined<<' '<<t.food<<' '<<t.works<<' '<<t.project<<' '<<t.built<<' '<<t.loyalty<<' '<<t.name<<' '<<t.damage<<' '<<t.veteran<<' '<<t.seen<<' '<<t.disaster<<' '<<t.influence<<' '<<t.pressure;
        for(int n:t.specialists)s<<' '<<n;
        s<<' '<<t.workers<<' '<<t.improvement<<' '<<t.settlers<<' '<<t.ready<<' '<<t.paved<<' '<<t.camp;
        for(int p:t.pending)s<<' '<<p;
        // High bits add graduates, ships and aircraft only where present.
        // The low bits retain the v7 turn order layout.
        int mask=0;
        for(int k=0;k<Units;++k)if(t.moved[k]||t.held[k])mask|=1<<k;
        for(int k=0;k<Worker;++k)if(t.graduates[k]||t.movedGrads[k])mask|=1<<(Units+k);
        if(t.ship!=-1||t.hull||t.sailed)mask|=shipBit;
        if(t.fighters||t.bombers||t.fightersUsed||t.bombersUsed||t.intercepted)mask|=aircraftBit;
        s<<' '<<mask;
        for(int k=0;k<Units;++k)if(mask&(1<<k))s<<' '<<t.moved[k]<<' '<<t.held[k];
        for(int k=0;k<Worker;++k)if(mask&(1<<(Units+k)))s<<' '<<t.graduates[k]<<' '<<t.movedGrads[k];
        if(mask&shipBit)s<<' '<<t.ship<<' '<<t.hull<<' '<<t.sailed;
        if(mask&aircraftBit)s<<' '<<t.fighters<<' '<<t.bombers<<' '<<t.fightersUsed<<' '<<t.bombersUsed<<' '<<t.intercepted;
        s<<' '<<t.autoWorkers<<' '<<t.guard;
        // Keep each worker's usage in order: moved, then held, then ready.
        for(int i=0;i<t.workers&&i<int(t.builds.size());++i)s<<' '<<t.builds[i];
        s<<' '<<t.district<<' '<<t.fortified<<' '<<t.traits<<' '<<t.exploring<<' '<<t.chartBlocks<<' '<<t.chartGuards<<'\n';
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
    const int lastProject=legacy?Colony:version<4?Workers:version<7?WarCollege:version==7?Factory:Projects-1;
    // Buildings occupy Farm through Grid, then WarCollege up to the first ship.
    const int buildingEnd=version<4?WarCollege:version<8?lastProject+1:PatrolBoat;
    const uint64_t cityBuildings=buildingBit(buildingEnd)-buildingBit(WarCollege);
    const uint64_t buildings=(buildingBit(Army)-buildingBit(Farm))|cityBuildings;
    const int orderBits=(1<<Units)-1;
    const int allowedMask=version>=8?2*aircraftBit-1:orderBits;
    auto in=[](int n,int hi,int lo=0){return n>=lo&&n<=hi;};
    if(!(s>>w.seed>>w.climate>>w.players>>w.humans>>w.difficulty>>w.round>>w.active>>w.ap>>w.winner>>w.ending>>w.teams>>w.first>>w.rng)||
       w.seed<=0||!w.rng||!in(w.climate,2)||!in(w.players,4,2)||!in(w.humans,w.players,1)||!in(w.difficulty,2)||!in(w.round,Limit,1)||
       !in(w.active,w.players-1)||!in(w.first,w.players-1)||!in(w.ap,6)||!in(w.winner,w.players-1,-1)||!in(w.ending,Legacy,-1)||((w.ending<0)!=(w.winner<0))||(w.teams&&w.players!=4))return false;
    if(!legacy){
        if(!(s>>w.cols>>w.rows))return false;
        bool layout=false;
        for(int n=0;n<3;++n)layout|=w.cols==widths[n]&&w.rows==heights[n];
        if(!layout)return false;
    }
    for(auto& c:w.civ){
        if(!(s>>c.money>>c.ore>>c.culture>>c.favor>>c.research>>c.studied>>c.tech>>c.govt>>c.faith>>c.tax>>c.stage>>c.era>>c.focus)||
           !in(c.money,10000000)||!in(c.ore,1000000)||!in(c.culture,1000000)||!in(c.favor,100000)||!in(c.research,TechCount-1,-1)||
           !in(c.studied,1000000)||!in(c.tech,(1<<TechCount)-1)||!in(c.govt,3)||!in(c.faith,3)||!in(c.tax,2)||!in(c.stage,3)||!in(c.era,5)||!in(c.focus,5))return false;
        // Earlier saves have only an active topic. Keep the default empty queue.
        if(version>=4){
            for(int& topic:c.researchQueue)if(!(s>>topic)||!in(topic,TechCount-1,-1))return false;
            if(!validResearch(c)||!(s>>c.officers)||(c.officers&&!c.knows(Writing)))return false;
            if(version>=6&&(!(s>>c.lostRound>>c.lostTo>>c.lostCity)||!in(c.lostRound,w.round)))return false;
        }
    }
    for(auto& row:w.links)for(auto& l:row){
        if(!(s>>l.trade>>l.peace>>l.embargo>>l.intel>>l.opinion>>l.offer)||!in(l.trade,10)||!in(l.peace,8)||!in(l.embargo,6)||!in(l.intel,4)||!in(l.opinion,50,-50)||!in(l.offer,version>=7?3:2))return false;
        if(version>=4&&(!(s>>l.war>>l.warStart)||(l.war?!in(l.warStart,w.round,1):l.warStart!=0)))return false;
        // Existing routes grant no border access when imported.
        if(version>=7&&(!(s>>l.open)||!in(l.open,l.trade)))return false;
    }
    for(int a=0;a<Players;++a)for(int b=0;b<Players;++b){
        const auto& treaty=w.links[a][b];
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
        if(legacy&&!w.inside(i)){t.terrain=6;continue;}
        if(!(s>>t.terrain>>t.resource>>t.owner>>t.army>>t.pop>>t.governor>>t.jobs>>t.mined>>t.food>>t.works>>t.project>>t.built>>t.loyalty>>t.name>>t.damage>>t.veteran>>t.seen>>t.disaster>>t.influence>>t.pressure)||
           !in(t.terrain,6)||!in(t.resource,4)||!in(t.owner,w.players-1,-1)||!in(t.army,99)||!in(t.pop,12)||!in(t.jobs,4)||!in(t.mined,42)||!in(t.food,10000)||!in(t.works,workCost(w,Colony))||
           !in(t.project,lastProject)||(t.built&~buildings)||((t.built&cityBuildings)&&!t.pop)||
           (t.has(WarCollege)&&(!t.pop||t.owner<0||!w.civ[t.owner].officers))||
           !in(t.loyalty,100)||!in(t.name,100000)||!in(t.damage,3)||!in(t.veteran,3)||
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
            for(auto& n:t.specialists)if(!(s>>n)||!in(n,t.army))return false;
            if(!(s>>t.workers>>t.improvement)||!in(t.workers,6)||!in(t.improvement,version>=4?Fishery:Road))return false;
            if(version>=4&&(!(s>>t.settlers)||!in(t.settlers,6)))return false;
            if(!(s>>t.ready)||!in(t.ready,version<4?Worker:Settler,-1)||
                (t.ready>=0&&(!t.pop||!troops(t,t.ready)))||
                troops(t,Infantry)<0||(t.improvement&&t.pop)||
                (t.terrain==6&&(t.workers||t.settlers||(t.improvement&&t.improvement!=Fishery)))||
                (t.improvement==Fishery&&(t.terrain!=6||t.owner<0))||
                (!w.inside(i)&&t.terrain!=6))return false;
            // Earlier campaigns only had standalone roads. A second road
            // flag is valid exclusively on fields with an economic project.
            if(version>=3){
                if(!(s>>t.paved>>t.camp)||!in(t.camp,w.players-1,-1))return false;
                for(auto& p:t.pending)if(!(s>>p)||!in(p,lastProject))return false;
                if(t.paved&&t.improvement!=Crops&&t.improvement!=Quarry&&t.improvement!=Sawmill)return false;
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
                for(int k=0;k<Units;++k)if(mask&(1<<k)){
                    const int n=troops(t,k);
                    if(!(s>>t.moved[k]>>t.held[k])||!in(t.moved[k],n)||
                       !in(t.held[k],n-t.moved[k])||(!t.moved[k]&&!t.held[k]))return false;
                }
                for(int k=0;k<Worker;++k)if(mask&(1<<(Units+k))){
                    const int n=troops(t,k);
                    int& trained=t.graduates[k];
                    int& moved=t.movedGrads[k];
                    if(!(s>>trained>>moved)||!in(trained,n,1)||!in(moved,trained)||
                       moved>t.moved[k]||trained-moved>n-t.moved[k])return false;
                }
                // A vessel may be visiting another nation's coastal district.
                if(mask&shipBit){
                    if(!(s>>t.ship>>t.hull>>t.sailed)||!w.inside(i)||t.terrain!=6||
                       !in(t.ship,w.players-1)||!in(t.hull,3,1)||(t.sailed&&t.ship!=w.active))return false;
                }
                if(mask&aircraftBit){
                    const int slots=hangarCapacity(t);
                    // Interception can occur during an opposing turn.
                    if(!(s>>t.fighters>>t.bombers>>t.fightersUsed>>t.bombersUsed>>t.intercepted)||
                       !t.pop||(!t.fighters&&!t.bombers)||!in(t.fighters,slots)||!in(t.bombers,slots)||
                       !in(t.fightersUsed,t.fighters)||!in(t.bombersUsed,t.bombers)||
                       ((t.fightersUsed||t.bombersUsed)&&t.owner!=w.active)||(t.intercepted&&!t.fighters))return false;
                }
                // City policy persists across turns for every seat.
                if(!(s>>t.autoWorkers)||(t.autoWorkers&&(!t.pop||t.owner<0)))return false;
                if(!(s>>t.guard)||!in(t.guard,10)||(t.guard&&(!t.army||t.side()<0)))return false;
                if((t.workers||t.settlers)&&t.side()<0)return false;
                for(int j=0;j<t.workers;++j)
                    if(!(s>>t.builds[j])||!in(t.builds[j],t.side()==w.active?3:0))return false;
                if(!(s>>t.district>>t.fortified)||!in(t.district,N-1,-1)||!in(t.fortified,(1<<Worker)-1))return false;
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
    return (s>>std::ws).eof()&&towns(w,w.winner>=0?w.winner:w.active)>0;
}
}
bool save(const World& w,const std::wstring& path){
    auto body=serialize(w);auto tmp=path+L".writing";
    auto header="EMPIRES-8 "+std::to_string(checksum(body))+'\n';
    if(header.size()+body.size()>maxSaveBytes)return false;
    std::ofstream out(std::filesystem::path(tmp),std::ios::binary);
    out<<header<<body;
    out.close();
    return out.good()&&MoveFileExW(tmp.c_str(),path.c_str(),MOVEFILE_WRITE_THROUGH|MOVEFILE_REPLACE_EXISTING);
}
bool load(World& target,const std::wstring& path){
    std::ifstream file(std::filesystem::path(path),std::ios::binary|std::ios::ate);
    const std::streamoff size=file.tellg();
    if(!file||size<16||size>std::streamoff(maxSaveBytes))return false;
    file.seekg(0);
    std::string label;uint32_t key=0;
    if(!(file>>label>>key)||file.get()!='\n')return false;
    if(label.size()!=9||label.compare(0,8,"EMPIRES-")!=0||label[8]<'1'||label[8]>'8')return false;
    const int version=label[8]-'0';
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
