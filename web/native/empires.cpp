// Each private room owns a process. No client-supplied save files, seed or battle results.
#include "../../empires/android/native/engine.h"
#ifdef __wasi__
#include <cstring>
#include <type_traits>
#else
#include <iostream>
#endif
#include <sstream>

namespace {
bool validRounds(int limit){
    return limit==60||limit==120||limit==180||limit==240;
}

struct CampaignSettings {
    int difficulty=1,credits=115,ore=16,rounds=empire::Limit;
    std::array<int,empire::Players*2> ranks{};

    bool read(std::istream& args){
        // LAN sends only the original five fields. Online rooms can append
        // match settings and, if enabled, a credit/ore rank pair for each seat.
        if((args>>std::ws).eof())return true;
        if(!(args>>difficulty>>credits>>ore>>rounds)||difficulty<0||difficulty>2||
           (credits!=115&&credits!=250&&credits!=500&&credits!=1000)||
           (ore!=16&&ore!=50&&ore!=100&&ore!=200)||!validRounds(rounds))return false;
        if((args>>std::ws).eof())return true;
        for(auto& rank:ranks)if(!(args>>rank)||rank<0||rank>10)return false;
        return (args>>std::ws).eof();
    }
    void apply(empire::World& w)const{
        w.roundLimit=rounds;
        const auto balance=[](int base,int rank){return base+(base*rank+99)/100;};
        for(int side=0;side<w.players;++side){
            const int i=2*w.seat(side);
            w.civ[side].money=balance(credits,w.human(side)?ranks[i]:0);
            w.civ[side].ore=balance(ore,w.human(side)?ranks[i+1]:0);
        }
    }
};
}

namespace mobile {
using namespace empire;
std::string Engine::roomCommand(const std::string& line){
    static const std::string invalid=R"({"error":"Invalid campaign order."})";
    std::istringstream args(line);
    int seat=-2,a=0,b=0,c=0,d=0,e=0;
    std::string op;
    args>>seat>>op>>a>>b>>c>>d>>e;
    auto& w=world;
    if(!ready){
        CampaignSettings settings;
        if(!args||seat!=-1||op!="init"||a<2||a>4||b<1||b>a||c<0||c>=MapSizes||
                d<1||d>999999||e<0||e>2||!settings.read(args))return invalid;
        start(w,d,e,a,b,false,settings.difficulty,c,true);
        settings.apply(w);
        ready=true;
        return "{}";
    }
    if(seat<0||seat>=w.humans)return invalid;
    if(op=="state")return viewFor(seat);
    if(w.winner>=0)return R"({"error":"The campaign has ended."})";
    if(w.active!=seat||!towns(w,seat))return R"({"error":"Wait for your turn."})";
    if(op=="end"){
        advance(w);
        while(w.winner<0 && !w.human(w.active)){
            computer(w);
#ifdef __wasi__
            // An online action must not simulate the remainder of an AI-only
            // campaign. Credit the conqueror and end as soon as play is over.
            if(w.winner<0){
                bool humanAlive=false;
                for(int player=0;player<w.humans;++player)
                    if(towns(w,player)){humanAlive=true;break;}
                if(!humanAlive){w.winner=w.active;w.ending=Elimination;break;}
            }
#endif
            if(w.winner<0)advance(w);
        }
        return R"({"message":"Turn completed"})";
    }
    // Only confirmed/not-confirmed is accepted. A tactical outcome is never
    // provided by a browser. Desktop and mobile save operations stay private.
    if(op=="new"||op=="resume"||op=="save"||op=="init"||e<0||e>1||
       a<0||a>=N||b<0||b>=N||c< -1||c>=N||d< -1||d>=N)return invalid;
    if(op=="tech"&&a>=TechCount)return invalid;
    if(op=="move"&&d!=0&&d!=1)return invalid;
    if(op=="act"&&c!=Special&&d!=-1)return invalid;
    return request(op,a,b,c,d,e,"");
}
}

#ifdef __wasi__
namespace {
mobile::Engine engine;
char message[8192];
std::string response;
uint8_t checkpoint[1000000];

// Versioned, private server state. Encode fields explicitly, never pointers,
// object padding, a browser-supplied save file, or a heap image. Most tiles
// differ from their defaults only in terrain, resource and exploration flags.
template<bool reading> struct Archive {
    uint32_t limit,pos=0;
    bool ok=true;

    void bytes(void* data,uint32_t n){
        if(!ok||n>limit-pos){ok=false;return;}
        if constexpr(reading)std::memcpy(data,checkpoint+pos,n);
        else std::memcpy(checkpoint+pos,data,n);
        pos+=n;
    }
    template<typename T> void field(T& value){
        static_assert(std::is_integral_v<T>);
        if constexpr(std::is_same_v<T,bool>){
            uint8_t flag=value;
            bytes(&flag,1);
            if(flag>1)ok=false;
            value=flag!=0;
        }else bytes(&value,sizeof(value));
    }
    template<size_t N> void field(std::array<int,N>& data){
        static_assert(N<=32);
        uint32_t mask=0;
        if constexpr(reading)data.fill(0);
        else for(size_t i=0;i<N;++i)if(data[i])mask|=1u<<i;
        field(mask);
        for(size_t i=0;i<N;++i)if(mask&(1u<<i))field(data[i]);
    }
    template<typename... Fields> void pack(Fields&... fields){(field(fields),...);}
    void tile(empire::Tile& t){
        static constexpr empire::Tile blank{};
        uint8_t tag=0,index=0;
        if constexpr(reading)field(tag);
        const auto visit=[&](auto member){
            ++index;
            if constexpr(reading){
                if(tag==index){field(t.*member);field(tag);}
            }else if(t.*member!=blank.*member){
                field(index);
                field(t.*member);
            }
        };
        using T=empire::Tile;
        // A terminal zero makes empty land cost one byte. Changing this
        // member order requires a new checkpoint format identifier.
        const auto fields=[&](auto... members){(visit(members),...);};
        fields(&T::terrain,&T::resource,&T::owner,&T::army,&T::pop,&T::cultural,&T::governor,
               &T::jobs,&T::mined,&T::specialists,&T::graduates,&T::movedGrads,&T::workers,
               &T::improvement,&T::ready,&T::moved,&T::held,&T::settlers,&T::district,&T::guard,
               &T::fortified,&T::exploring,&T::autoWorkers,&T::builds,&T::camp,&T::paved,&T::built,
               &T::ship,&T::hull,&T::sailed,&T::vessel,&T::mine,&T::mineParent,&T::raid,
               &T::cargoRank,&T::cargoTraits,&T::submerged,&T::cargo,&T::cargoGrads,
               &T::deckFighters,&T::deckTorpedoes,&T::usedDeckFighters,&T::usedDeckTorpedoes,
               &T::aaSpent,&T::jammed,&T::radarBoost,&T::surveyed,&T::reactions,&T::reload,
               &T::supplied,&T::trail,&T::planes,&T::planesUsed,&T::fighters,&T::bombers,
               &T::fightersUsed,&T::bombersUsed,&T::intercepted,&T::food,&T::works,
               &T::project,&T::loyalty,&T::name,&T::damage,&T::veteran,&T::traits,&T::wallLoss,
               &T::wallHit,&T::warProject,&T::warWorks,&T::pending,&T::chartBlocks,
               &T::chartGuards,&T::seen,&T::disaster,&T::influence,&T::pressure);
        if constexpr(!reading)field(tag);
        if(tag)ok=false;
    }
    bool transfer(empire::World& w){
        // Standard campaigns retain the original wire format. A custom limit
        // needs one more field. Initial resources and ranks already took effect
        // in the nation balances, so restoring must never award them again.
        constexpr uint32_t standard=0x454d5001,custom=0x454d5002;
        uint32_t version=w.roundLimit==empire::Limit?standard:custom;
        field(version);
        if(!ok||(version!=standard&&version!=custom))return false;
        if(version==custom)field(w.roundLimit);
        else w.roundLimit=empire::Limit;
        pack(w.seed,w.climate,w.players,w.humans,w.difficulty,w.round,w.active,w.ap,
             w.winner,w.ending,w.teams,w.first,w.uncharted,w.origins,w.contacts,w.rng,w.cols,w.rows);
        const int size=w.sizeIndex();
        if(!ok||w.cols!=empire::widths[size]||w.rows!=empire::heights[size]||
           !validRounds(w.roundLimit)||w.round<1||w.round>w.roundLimit||w.difficulty<0||w.difficulty>2||
           w.players<2||w.players>empire::Players||w.humans<1||w.humans>w.players||
           w.active<0||w.active>=w.players||w.first!=0)return false;
        for(auto& c:w.civ)
            pack(c.lostRound,c.lostTo,c.lostCity,c.money,c.ore,c.culture,c.favor,c.research,
                 c.studied,c.tech,c.officers,c.mobilized,c.prosperityTurns,c.influenceTurns,
                 c.concordTurns,c.voyage,c.govt,c.faith,c.tax,c.stage,c.era,c.focus,c.researchQueue);
        for(auto& row:w.links)for(auto& l:row)
            pack(l.trade,l.peace,l.embargo,l.intel,l.opinion,l.offer,l.war,l.warStart,l.open,l.brokered);
        for(auto& log:w.log){
            uint32_t count=log.size();
            field(count);
            if(!ok||count>48)return false;
            if constexpr(reading)log.resize(count);
            for(auto& entry:log){
                uint32_t n=entry.size();
                field(n);
                if(!ok||n>limit-pos)return false;
                if constexpr(reading)entry.resize(n);
                bytes(entry.data(),n);
            }
        }
        for(int y=0;y<w.rows&&ok;++y)for(int x=0;x<w.cols;++x)tile(w.tiles[y*empire::Cols+x]);
        return ok;
    }
};
}
uint32_t mobile::Engine::saveRoom(){
    Archive<false> writer{sizeof(checkpoint)};
    return ready&&writer.transfer(world)?writer.pos:0;
}
bool mobile::Engine::restoreRoom(uint32_t size){
    if(!size||size>sizeof(checkpoint))return false;
    // A failed load must never leave a usable partially restored world.
    ready=false;
    world=empire::World{};
    Archive<true> reader{size};
    ready=reader.transfer(world)&&reader.pos==size;
    return ready;
}
extern "C" char* input(){return message;}
extern "C" const char* run(){
    message[sizeof(message)-1]=0;
    response=engine.roomCommand(message);
    return response.c_str();
}
extern "C" uint8_t* buffer(){return checkpoint;}
extern "C" uint32_t save(){return engine.saveRoom();}
extern "C" int restore(uint32_t size){return engine.restoreRoom(size);}
#else
int main(){
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    mobile::Engine engine;
    std::string line;
    while(std::getline(std::cin,line))
        std::cout<<engine.roomCommand(line)<<'\n'<<std::flush;
}
#endif
