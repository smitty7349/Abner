#include "world.h"
#include <algorithm>
#include <cmath>
#include <utility>
namespace empire {
using std::string;
using std::min;
using std::max;
using std::clamp;
using std::to_string;

const Item projects[Projects]={
    {"Idle","No production assigned",0,-1},
    {"Terraces","+3 food, +2 housing",22,-1},
    {"Foundry","+4 work, +1 ore",32,Tools},
    {"Market","+5 credits, +2 per route",30,Writing},
    {"Academy","+6 science, +1 per rare deposit",36,Writing},
    {"Walls","1 siege layer, +4 defense, +1 loyalty",34,-1},
    {"Sanctuary","+5 culture, enables conversion",38,Philosophy},
    {"Residences","+5 housing, +1 loyalty",30,Irrigation},
    {"Port","+6 credits and +2 food on coast",46,Sailing},
    {"Power grid","+5 work, +3 science",66,Electricity},
    {"Infantry","Affordable foot soldiers. Hold the line.",20,-1},
    {"Orbital station","First space step, +8 science",146,Rocketry},
    {"Lunar base","Second space step, +5 ore",204,Fusion},
    {"Colony ship","Launch a colony ship. Hold home to guide it",360,Fusion},
    {"Scouts","Fast riders. Reveal 3 hexes. Hunt archers and guns.",16,-1},
    {"Archers","Volley at range 2. Steel adds one hex.",20,-1},
    {"Tanks","Break open ground. Vulnerable to guns.",34,Engines},
    {"Artillery","Bombard from 3 to 5 hexes away.",30,Steel},
    {"Workers","Three builds and one move. Improve tiles or help city construction.",15,-1},
    {"Settler","Found a city on owned land at least 3 hexes from another city.",32,-1},
    {"Military academy","Local recruits +1 ATK / DEF. Army limit 6 to 12.",48,Writing},
    {"Bank","+8 credits per turn",58,Banking},
    {"Factory","+7 work per turn for construction and training",78,Engines},
    {"Disaster shelter","District disasters last 1 round. Protects grassland.",38,Irrigation},
    {"Weather network","Prevents disasters on land and water",82,Electricity},
    {"Garden district","+4 food and +2 culture",70,Steel},
    {"Stock exchange","+9 credits and +3 per trade route",96,Computing},
    {"University","+5 science",62,Philosophy},
    {"Research institute","+8 science",105,Computing},
    {"Bastion","2 siege layers total, +3 defense",54,Steel},
    {"Citadel","3 layers total, +4 defense, +2 loyalty",88,Engines},
    {"Cathedral","+5 culture and +1 loyalty",60,Banking},
    {"National monument","+8 culture",92,Electricity},
    {"Harbor","+3 credits and +2 food",62,Steel},
    {"Naval station","+3 work. Builds patrol boats.",90,Engines},
    {"Barracks","+1 work and +1 city defense",22,-1},
    {"Garrison","+2 city defense and +1 loyalty",34,Tools},
    {"Climate lab","+3 food and +4 science",94,Computing},
    {"Airstrip","+2 work and +2 science",44,Steel},
    {"Airbase","One fighter and one bomber berth",70,Engines},
    {"Air command","Double hangars and +2 flight range",98,Computing},
    {"Patrol boat","Sail 5 hexes. Fire at ships or shore troops.",38,Engines},
    {"Fighter","Strafe or intercept near your airbase",48,Engines},
    {"Bomber","Hit a target and its six neighbors",58,Engines},
    {"Spearmen","Brace to repel mounted charges",18,-1},
    {"Cavalry","Charge exposed archers and guns on open land",26,Tools},
    {"Shield guard","Shield a formation from arrows",22,Writing},
    {"Battering ram","Breach 4 wall defense with an escort",28,Tools},
    {"Marines","Guard the beach after landing",28,Steel},
    {"Combat engineers","Restore raided links or cut trails",24,Steel},
    {"Riflemen","Overwatch against the next assault",26,Steel},
    {"Anti-tank gun","Dig in against enemy armor",30,Engines},
    {"Mobile flak","Defend nearby forces from aircraft",32,Engines},
    {"Armored car","Scout roads and disrupt routes",28,Engines},
    {"Supply column","Extend a nearby march from a friendly road",30,Engines},
    {"Airborne infantry","Drop behind enemy lines with an air transport",36,Computing},
    {"Rocket battery","Range 4-6, hits three tiles. Reload one turn",54,Rocketry},
    {"Mobile radar","Extend a flak or fighter screen",38,Computing},
    {"Siege walker","Heavy siege. Ignores up to 6 wall defense",92,Fusion},
    {"Galley","Coastal scout. Ram adjacent ships",24,Sailing},
    {"Troop transport","Ferry three troops to an open beach",32,Steel},
    {"Frigate","Broadside at range 2-3",42,Steel},
    {"Privateer","Raid a coastal road or fishery",34,Steel},
    {"Fleet tender","Repair an adjacent ship",36,Steel},
    {"Destroyer","Detect submarines and sweep mines",44,Engines},
    {"Submarine","Hide and ambush ships with torpedoes",56,Computing},
    {"AA cruiser","Protect nearby ships from air strikes",52,Electricity},
    {"Battleship","Heavy guns against ships and coastal troops",84,Rocketry},
    {"Fleet carrier","Launch two embarked planes",100,Computing},
    {"Minelayer","Defend sea lanes with mines",40,Electricity},
    {"Observation plane","Survey distant targets for artillery",32,Engines},
    {"Air transport","Ferry foot troops or drop paratroopers",46,Engines},
    {"Torpedo bomber","Hunt enemy ships and revealed subs",54,Engines},
    {"Gunship","Strike exposed armor",60,Computing},
    {"Electronic warfare plane","Suppress an air defense reaction",52,Computing},
    {"Interceptor","Long-range intercept patrol",56,Rocketry}
};
const Item techs[TechCount]={
    {"Irrigation","Shelters, residences and +1 food per city",32,-1},
    {"Metallurgy","Foundries and +1 ore per turn",35,-1},
    {"Writing","Academies, trading posts, beliefs, surveys",42,-1},
    {"Navigation","Ports, remote coastal marches",68,Irrigation},
    {"Steel","Artillery and stronger infantry",98,Tools},
    {"Philosophy","Councils, sanctuaries and pacts",110,Writing},
    {"Banking","Banks, cathedrals and +4 credits per route",130,Writing},
    {"Electricity","Solar farms, weather networks, grids, +1 order",230,Steel},
    {"Engines","Factories, tanks and longer marches",230,Steel},
    {"Computing","Espionage and +3 science per city",360,Electricity},
    {"Rocketry","Build the orbital station",470,Engines},
    {"Fusion","Unlock the lunar base and colony",650,Computing},
    {"Stellar physics","Doubles colony ship travel speed",1600,Fusion}
};
const char* governments[4]={"Council","Guilds","Republic","Command"};
const char* beliefs[4]={"Unaligned","Harvest","Inquiry","Voyages"};
static uint32_t roll(World& w,unsigned bound){
    w.rng^=w.rng<<13;w.rng^=w.rng>>17;w.rng^=w.rng<<5;return w.rng%bound;
}
void notify(World& w,int s,const string& message){
    if(s<0||s>=w.players)return;
    auto& messages=w.log[s];
    messages.insert(messages.begin(),to_string(w.round)+"   "+message);
    if(messages.size()>48)messages.resize(48);
}
static void news(World& w,int subject,const string& message,int other=-1){
    for(int s=0;s<w.players;++s)if(w.met(s,subject)&&(other<0||w.met(s,other)))notify(w,s,message);
}
string cityName(const Tile& t){
    static const char* names[]={"Brinefall","Bellwood","Cinder","Solis","Seaward","Orchard","Ashgate","Vesper",
        "Tern Bay","Laurel","Forge","Halo","Islewatch","Elm","Obsidian","Iris","Reef","Mossbank","Cobalt","Aster",
        "Sailrock","Fern","Copper","Aurora","Lowtide","Alder","Kestrel","Zora","Haven","Thorn","Spire","Altair"};
    return string(names[t.name%32])+(t.name>=32?" "+to_string(t.name/32+1):"");
}
std::vector<int> World::nearTiles(int i)const{
    std::vector<int> ring;ring.reserve(6);
    const int row=i/Cols,col=i%Cols;
    for(int y=row-1;y<=row+1;++y){
        const int left=col-1+(y==row?0:row%2);
        for(int x=left;x<=left+(y==row?2:1);++x){
            int j=index(x,y);
            if(j>=0&&j!=i)ring.push_back(j);
        }
    }
    return ring;
}
static int mask(const World& w,int s){return w.teams?3<<(s&~1):1<<s;}
Ground ground(const Tile& t){
    Ground g;
    if(t.army){
        switch(t.terrain){
        case 1:g.defense=2;break;
        case 2:g.defense=3;g.sight=1;break;
        case 3:g.attack=2;break;
        case 5:g.defense=t.fortified?3:1;break;
        }
    }
    if(t.owner>=0&&!t.pop&&!t.disaster&&(t.army||t.workers)){
        g.food=t.terrain==0;
        g.credits=t.terrain==4;
    }
    return g;
}
static void discover(World& w,int a,int b){
    if(b<0||b>=w.players||w.met(a,b))return;
    w.contacts[a]|=1<<b;
    w.contacts[b]|=1<<a;
    notify(w,a,string("First contact with ")+nations[b]+". Press D for relations.");
    notify(w,b,string("First contact with ")+nations[a]+". Press D for relations.");
}
void sight(World& w){
    for(auto& t:w.tiles)t.seen&=0xf0f;
    for(int i=0;i<w.endIndex();++i){
        const auto& t=w.tiles[i];
        if(t.ship>=0){
            int fleet=mask(w,t.ship),reach=t.vessel==Galley?3:max(5,shipSpeed(t.vessel));
            for(int y=max(0,i/Cols-reach);y<=min(w.rows-1,i/Cols+reach);++y)
                for(int x=i%Cols-reach;x<=i%Cols+reach;++x){
                    int j=w.index(x,y);if(j>=0&&w.distance(i,j)<=reach)w.tiles[j].seen|=fleet*17;
                }
        }
        if(t.side()<0)continue;
        int bits=mask(w,t.side()),radius=((t.pop||troops(t,Scout)||(t.road()&&troops(t,Car)))?3:1)+ground(t).sight;
        for(int y=max(0,i/Cols-radius);y<=min(w.rows-1,i/Cols+radius);++y)
            for(int x=i%Cols-radius;x<=i%Cols+radius;++x){
                int j=w.index(x,y);if(j>=0&&w.distance(i,j)<=radius)w.tiles[j].seen|=bits*17;
            }
    }
    for(auto& t:w.tiles)if(t.side()>=0)for(int s=0;s<w.players;++s)
        if(w.links[s][t.side()].intel)t.seen|=mask(w,s);
    if(!w.uncharted)return;
    // Knowledge of a nation persists. Meeting one does not reveal its map.
    for(int s=0;s<w.players;++s){
        if((w.contacts[s]|mask(w,s))==(1<<w.players)-1)continue;
        for(int i=0;i<w.endIndex();++i){
            const auto& t=w.tiles[i];
            if((t.owner<0&&t.camp<0&&t.ship<0)||!visible(w,s,i))continue;
            discover(w,s,t.owner);
            discover(w,s,t.camp);
            if(t.ship>=0&&shipVisible(w,s,i))discover(w,s,t.ship);
        }
    }
}
bool visible(const World& w,int s,int i){
    if(!w.inside(i))return false;
    if(s<0)return true;
    auto& t=w.tiles[i];
    return (t.surveyed&(1<<s))||(t.seen&(0x110<<s))||(t.side()>=0&&w.links[s][t.side()].intel>0);
}
int towns(const World& w,int s){
    int n=0;for(auto& t:w.tiles)n+=t.owner==s&&t.pop>0;return n;
}
int land(const World& w,int s){
    int n=0;for(auto& t:w.tiles)n+=t.owner==s;return n;
}
int capital(const World& w,int s){
    if(w.tiles[w.home(s)].owner==s&&w.tiles[w.home(s)].pop)return w.home(s);
    int best=-1;
    for(int i=0;i<w.endIndex();++i)if(w.tiles[i].owner==s&&w.tiles[i].pop&&(best<0||w.tiles[i].pop>w.tiles[best].pop))best=i;
    return best;
}
static bool coast(const World& w,int i){
    if(w.tiles[i].terrain==4)return true;
    for(int n:w.nearTiles(i))if(w.inside(n)&&w.tiles[n].terrain==6)return true;
    return false;
}
int capacity(const Tile& t){return 5+2*t.has(Farm)+5*t.has(House);}
int growth(const Tile& t){return 9+4*t.pop;}
int actionCount(const World& w,int s){return 4+(towns(w,s)>=3)+w.civ[s].knows(Electricity);}
int armyLimit(const World& w,int side){
    if(side<0||side>=w.players)return 12;
    const auto& c=w.civ[side];
    if(!c.officers)return 3;
    return !c.knows(Steel)?6:c.knows(Engines)?12:9;
}
bool hasGeneral(const World& w,const Tile& t){
    return t.side()>=0&&t.army==12&&armyLimit(w,t.side())==12;
}
int recruit(const World& w,int s){return 2+w.civ[s].knows(Steel);}
int troops(const Tile& t,int kind){
    if(kind==Worker)return t.workers;
    if(kind==Settler)return t.settlers;
    if(kind==Infantry){
        int count=t.army;for(int n:t.specialists)count-=n;return count;
    }
    return kind>=Scout&&kind<Worker?t.specialists[kind-1]:0;
}
int batch(const World& w,int s,int kind){
    return kind==Infantry?recruit(w,s):1;
}
int trainedKind(int p){
    for(int k=0;k<Units;++k)if(training[k]==p)return k;
    return -1;
}
static int missingSlots(const World& w,const Tile& t,int k){
    const int available=k>=Worker?6-troops(t,k):armyLimit(w,t.owner)-t.army;
    return max(0,batch(w,t.owner,k)-available);
}
static bool room(const World& w,const Tile& t,int k){
    return !missingSlots(w,t,k);
}
int deploymentShortfall(const World& w,int i){
    if(!w.inside(i))return 0;
    const auto& t=w.tiles[i];
    const int k=trainedKind(activeProject(w,t));
    return t.pop&&t.owner>=0&&k>=0?missingSlots(w,t,k):0;
}
bool deploymentReady(const World& w,int i){
    if(!w.inside(i))return false;
    const auto& t=w.tiles[i];
    int project=activeProject(w,t);
    return t.pop&&t.owner>=0&&trainedKind(project)>=0&&activeWork(w,t)>=workCost(w,project);
}
int deployable(const Tile& t,int k){
    if(k>=0&&k<Units)return max(0,troops(t,k)-t.moved[k]);
    if(k!=-1)return 0;
    int n=t.army;
    for(int type=0;type<Worker;++type)n-=t.moved[type];
    return max(0,n);
}
int militaryMask(const Tile& t,int kind){
    if(kind< -1||kind>=Worker)return 0;
    int bits=0;
    for(int k=0;k<Worker;++k)if((kind<0||kind==k)&&troops(t,k))bits|=1<<k;
    return bits;
}
bool fortifyGroup(World& w,int i,int kind){
    if(!w.inside(i)||w.winner>=0)return false;
    auto& t=w.tiles[i];int bits=militaryMask(t,kind);
    if(t.side()!=w.active||!bits)return false;
    t.exploring&=~bits;
    if((t.fortified&bits)==bits)t.fortified&=~bits;
    else t.fortified|=bits;
    for(int k=0;k<Worker;++k)if(bits&(1<<k))t.held[k]=0;
    return true;
}
int readyCount(const Tile& t,int k){
    if(k<0&&(t.fortified||t.exploring)){
        int total=0;
        for(int j=0;j<Worker;++j)total+=readyCount(t,j);
        return total;
    }
    if(k>=0&&k<Worker&&((t.fortified|t.exploring)&(1<<k)))return 0;
    int n=deployable(t,k);
    if(k>=0&&k<Units)n-=t.held[k];
    else if(k==-1)for(int type=0;type<Worker;++type)n-=t.held[type];
    return max(0,n);
}
bool holdPosition(World& w,int tile,int kind){
    if(w.winner>=0||!w.inside(tile)||kind< -1||kind>=Units)return false;
    auto& t=w.tiles[tile];
    if(t.side()!=w.active||!deployable(t,kind))return false;
    t.exploring&=~militaryMask(t,kind);
    bool hold=readyCount(t,kind)>0;
    for(int k=0;k<Units;++k)if(kind==k||(kind<0&&k<Worker))
        {if(!(t.fortified&(1<<k)))t.held[k]=hold?deployable(t,k):0;}
    return true;
}
int sentCount(const Tile& t,int kind,Action a){
    int n=deployable(t,kind);
    if(reserveOrder(a))return min(n,max(0,t.army-1));
    return singleOrder(a)?min(n,1):n;
}
// Split mixed forces without converting types. Only explicit reserve orders
// and Rally preferentially leave an infantry guard. Losses use largest remainders.
using Ranks=std::array<int,Worker>;
static Ranks lineup(const Tile& t){
    Ranks r{};for(int k=0;k<Worker;++k)r[k]=troops(t,k);return r;
}
static int count(const Ranks& r){int n=0;for(int value:r)n+=value;return n;}
static Ranks portion(Ranks r,int n){
    int total=count(r);if(total<=n)return r;
    Ranks rem{};
    for(int k=0;k<Worker;++k){rem[k]=r[k]*n%total;r[k]=r[k]*n/total;}
    for(int left=n-count(r);left>0;--left){
        int best=int(std::max_element(rem.begin(),rem.end())-rem.begin());
        ++r[best];rem[best]=-1;
    }
    return r;
}
static Ranks column(const Tile& t,int kind,Action a,int limit=99){
    int n=min(sentCount(t,kind,a),limit);
    if(kind>=0){
        Ranks r{};if(kind<Worker)r[kind]=n;return r;
    }
    // Soldiers that already moved still satisfy the reserve requirement.
    Ranks r{};
    for(int k=0;k<Worker;++k)r[k]=deployable(t,k);
    if(reserveOrder(a)&&count(r)==t.army)for(auto& v:r)if(v){--v;break;}
    return portion(r,n);
}
int moveRange(const World& w,int i,int kind,Action a){
    int reach=w.civ[w.active].knows(Engines)?7:4;
    if(kind<Worker&&w.tiles[i].supplied)reach+=2;
    if(kind>=0)return reach+(kind==Scout?3:kind==Cavalry?2:kind==Walker?-2:0);
    // A reserve or single-unit order can send only scouts from a mixed stack.
    const auto sent=column(w.tiles[i],kind,a,armyLimit(w,w.active));
    if(sent[Scout]&&sent[Scout]==count(sent))reach+=3;
    if(sent[Walker])reach-=2;
    if(sent[Cavalry]&&sent[Cavalry]+sent[Scout]==count(sent))reach+=2;
    return reach;
}
static void applyRanks(Tile& t,const Ranks& r,int direction=1){
    t.army+=direction*count(r);
    for(int k=Scout;k<Worker;++k)t.specialists[k-1]+=direction*r[k];
}
// The field rating includes the whole formation. Only graduates who still
// have a move can lead a departing column or count toward its attack.
static Ranks graduatesIn(const Tile& t,const Ranks& force,bool readyOnly){
    Ranks grads{};
    for(int k=0;k<Worker;++k)
        grads[k]=min(force[k],t.graduates[k]-(readyOnly?t.movedGrads[k]:0));
    return grads;
}
// Moving some members of a stack uses the unheld members of that class first.
// Arrivals never refresh the counters of the soldiers already at their destination.
static Ranks depart(Tile& t,const Ranks& sent){
    auto grads=graduatesIn(t,sent,true);
    applyRanks(t,sent,-1);
    for(int k=0;k<Worker;++k)if(sent[k]){
        t.graduates[k]-=grads[k];t.reactions&=~(1<<k);
        t.fortified&=~(1<<k);t.exploring&=~(1<<k);
        t.held[k]=min(t.held[k],deployable(t,k));
    }
    return grads;
}
static void arrive(Tile& t,const Ranks& survivors,const Ranks& grads){
    applyRanks(t,survivors);
    for(int k=0;k<Worker;++k)if(survivors[k]){
        int trainedSurvivors=min(survivors[k],grads[k]);
        t.graduates[k]+=trainedSurvivors;t.movedGrads[k]+=trainedSurvivors;
        t.moved[k]+=survivors[k];t.exploring&=~(1<<k);
    }
}
// A formation carries one doctrine. A split inherits it, while a merger
// keeps the larger contingent's traits within the new weighted rank.
static void trimTraits(Tile& t){
    for(int flag:{Medics,Bulwark,Vanguard})if(choicesLeft(t)<0)t.traits&=~flag;
}
std::string promote(World& w,int i,int trait){
    if(!w.inside(i)||w.winner>=0)return "Select a formation in play.";
    auto& t=w.tiles[i];
    if(!t.army||t.side()!=w.active)return "Select your troops.";
    if(trait!=Vanguard&&trait!=Bulwark&&trait!=Medics)return "Unknown trait.";
    if(t.traits&trait)return "Already trained.";
    if(choicesLeft(t)<=0)return "Win another defended battle to earn a choice.";
    t.traits|=trait;
    notify(w,w.active,string(trait==Vanguard?"Vanguard":trait==Bulwark?"Bulwark":"Field medics")+" trained on hex "+to_string(w.hexNumber(i))+".");
    return "";
}
static void retain(Tile& t,int n){
    auto r=portion(lineup(t),n);
    t.army=0;t.specialists={};applyRanks(t,r);
    if(!t.army)t.veteran=t.traits=t.guard=0;
    for(int k=0;k<Worker;++k){
        // Keep graduates first within each surviving type. Losing troops
        // cannot give an already moved survivor a second order.
        int movedRegulars=t.moved[k]-t.movedGrads[k];
        t.graduates[k]=min(t.graduates[k],r[k]);
        t.movedGrads[k]=min(t.movedGrads[k],t.graduates[k]);
        t.moved[k]=t.movedGrads[k]+min(movedRegulars,r[k]-t.graduates[k]);
        t.held[k]=min(t.held[k],r[k]-t.moved[k]);
        if(!r[k]){t.reactions&=~(1<<k);t.fortified&=~(1<<k);t.exploring&=~(1<<k);}
    }
}
static void transferRanks(Tile& from,Tile& to,const Ranks& r){
    int n=count(r);if(!n)return;
    int total=to.army+n;
    to.veteran=(to.veteran*to.army+from.veteran*n+total/2)/total;
    if(n>to.army)to.traits=from.traits;
    trimTraits(to);
    auto grads=depart(from,r);
    arrive(to,r,grads);
    if(!from.army){from.veteran=from.traits=0;from.guard=0;if(!from.workers&&!from.settlers)from.camp=-1;}
    if(from.ready>=0&&!troops(from,from.ready))from.ready=-1;
}
static void transfer(const World& w,Tile& from,Tile& to,int kind,Action a){
    int roomLeft=armyLimit(w,from.side())-to.army;
    if(roomLeft>0)transferRanks(from,to,column(from,kind,a,roomLeft));
}
int price(const World& w,const Tile& t){return max(0,(workCost(w,activeProject(w,t))-activeWork(w,t))*3);}
static int routes(const World& w,int s){
    int n=0;for(int i=0;i<w.players;++i)n+=w.links[s][i].trade>0;return n;
}
static Yield localOutput(const World& w,int i){
    auto& t=w.tiles[i];int s=t.owner;
    if(s<0)return {};
    auto& c=w.civ[s];
    bool city=t.pop>0,active=city&&!t.damage;
    Yield y;
    y.ore=(t.resource==2)+(t.terrain==2&&city);
    y.culture=t.resource==3;
    y.science=t.resource==4;
    if(!city){
        if(t.disaster)return {};
        if(t.improvement==Quarry)y.ore+=2;
        if(t.resource==DuneGold)y.money+=t.improvement==Quarry?5:2;
        if(t.improvement==TradingPost&&!t.raid)y.money+=2+min(2,routes(w,s));
        if(t.road()&&!t.raid)y.money+=2;
        y.money+=ground(t).credits;
        return y;
    }
    int fields=0,industry=0,rare=0,farms=0,lumber=0,provisions=0,solar=0;
    for(int j=0;j<w.endIndex();++j){
        const auto& b=w.tiles[j];
        if(j==i||b.owner!=s||b.disaster||b.pop)continue;
        // Older frontiers and the starting ring can lack an explicit district.
        // Credit each staffed field once, even between two towns.
        if(b.terrain==0||b.resource==DuneOasis||b.improvement==SolarFarm){
            int food=b.resource==DuneOasis?2:ground(b).food;
            if((food||b.improvement==SolarFarm)&&(b.district>=0?b.district:closestCity(w,j,s))==i){
                provisions+=food;
                if(b.improvement==SolarFarm)solar+=3;
            }
        }
        if(b.district!=i&&(b.district>=0||w.distance(i,j)!=1))continue;
        fields+=(b.terrain==0)+(b.resource==1)*2;
        industry+=b.terrain==1||b.terrain==2;
        rare+=b.resource==4;
        farms+=b.improvement==Crops||(b.improvement==Fishery&&!b.raid);lumber+=b.improvement==Sawmill;
    }
    y.food=3+provisions+2*farms+(t.terrain==0)+2*(t.resource==1)+min(3,fields)+(s==1)+(c.faith==1)*2+
        c.knows(Irrigation)+(active?3*t.has(Farm)+2*t.has(Harbor):0)-t.pop/2;
    y.work=2+2*lumber+solar+t.pop/2+min(3,industry)+(c.govt==1)*2+(s==2)+(active?4*t.has(Mill)+5*t.has(Grid)+7*t.has(Factory):0);
    y.money=t.pop*(1+c.tax)/2+1+(s==0)+(c.faith==3)*2+(active?(5+2*routes(w,s))*t.has(Market)+6*t.has(Harbor)+8*t.has(Bank):0);
    if(!t.disaster&&t.resource==DuneGold)y.money+=2;
    if(!t.disaster&&t.resource==DuneOasis)y.food+=2;
    y.science+=2+t.pop/3+(s==3)*2+(c.faith==2)*2+3*c.knows(Computing)+(active?(6+rare)*t.has(School)+3*t.has(Grid):0);
    y.culture+=1+(c.govt==2)*2+(active?5*t.has(Temple):0);
    y.ore+=active&&t.has(Mill);
    if(active){
        y.food+=4*t.has(Garden)+2*t.has(DeepHarbor)+3*t.has(ClimateLab);
        y.work+=t.has(Barracks)+3*t.has(NavalStation)+2*t.has(Airstrip);
        y.money+=3*t.has(DeepHarbor)+(9+3*routes(w,s))*t.has(ExchangeHall);
        y.science+=2*t.has(Airstrip)+5*t.has(University)+8*t.has(Institute)+4*t.has(ClimateLab);
        y.culture+=2*t.has(Garden)+5*t.has(Cathedral)+8*t.has(Monument);
    }
    // Specialists leave their ordinary work. Larger cities supply more hands.
    int hands=1+t.pop/4;
    if(inWarMode(w,t)){
        // Borrow only as many specialists as the food budget can sustain.
        // During a shortage, put enough of them on farms to stabilize it.
        int surplus=y.food-(t.disaster?5:0);
        int farmers=clamp((1-surplus)/2,0,hands);
        int engineers=clamp(surplus+2*farmers,0,hands-farmers);
        y.food+=2*farmers-engineers;
        y.work=max(1,y.work+2*engineers-farmers);
    }else switch(t.jobs){
    case 1:y.food+=2*hands;y.work=max(1,y.work-hands);break;
    case 2:y.work+=2*hands;y.food-=hands;break;
    case 3:y.science+=2*hands;y.money-=hands;break;
    case 4:y.culture+=2*hands;y.money-=hands;break;
    }
    if(t.disaster){y.food-=5;y.work=max(1,y.work/2);y.ore=0;}
    if(t.loyalty<35){y.work/=2;y.money/=2;y.science/=2;}
    return y;
}
#include "road_aid.inl"
#include "trade_support.inl"
Yield output(const World& w,int i){
    auto y=localOutput(w,i);
    if(w.tiles[i].pop&&w.tiles[i].owner>=0){
        auto aid=roadPlan(w,w.tiles[i].owner)[i];
        y.food+=aid.food;y.work+=aid.work;
        addServiceIncome(w,i,y);
    }
    return y;
}
Yield income(const World& w,int s){
    auto& c=w.civ[s];int upkeep=0;
    Yield y{0,0,4+routes(w,s)*(8+4*c.knows(Banking)),1+int(c.knows(Tools))+5*(c.stage>=2),2+8*(c.stage>=1),0};
    for(int i=0;i<w.endIndex();++i)if(w.tiles[i].side()==s){
        // Domestic transfers cancel out in the national totals.
        auto a=localOutput(w,i);const auto& g=w.tiles[i];
        if(g.pop)addServiceIncome(w,i,a);
        upkeep+=g.army;
        if(g.army)for(int k=1;k<Worker;++k)upkeep+=(supplyCost(k)-1)*troops(g,k);
        y.food+=a.food;y.work+=a.work;y.money+=a.money;y.ore+=a.ore;y.science+=a.science;y.culture+=a.culture;
    }
    for(const auto& t:w.tiles)if(t.ship==s&&t.vessel==Transport)
        for(int k=0;k<Worker;++k)upkeep+=t.cargo[k]*supplyCost(k);
    y.money-=upkeep/6;
    return y;
}
// Let the founding district and national yields suggest an opening.
// Every path retains a base chance, and the victory rules are shared.
static int openingFocus(World& w,int s){
    std::array<int,Legacy> weight{};
    for(int path:victoryPaths)weight[path]=20;
    switch(s){
    case 0:weight[Wealth]+=7;weight[Council]+=5;break;
    case 1:weight[Culture]+=7;weight[Wealth]+=5;break;
    case 2:weight[Domination]+=7;weight[Space]+=5;break;
    case 3:weight[Space]+=7;weight[Culture]+=5;break;
    }
    for(int i:w.nearTiles(w.home(s)))if(w.inside(i)){
        const auto& t=w.tiles[i];
        if(t.terrain==6||t.terrain==4)weight[Council]+=2;
        if(t.terrain==1||t.terrain==2){++weight[Domination];++weight[Space];}
        if(t.resource==1||t.resource==DuneOasis||t.resource==DuneGold)weight[Wealth]+=2;
        if(t.resource==2)weight[Domination]+=2;
        if(t.resource==3)weight[Culture]+=3;
        if(t.resource==4)weight[Space]+=3;
    }
    int total=0;
    for(int v:weight)total+=v;
    int draw=int(roll(w,total));
    for(int path:victoryPaths)if((draw-=weight[path])<0)return path;
    return Space;
}
void start(World& w,int seed,int climate,int players,int humans,bool teams,int difficulty,int size,bool uncharted){
    w=World{};w.layout(clamp(size,0,MapSizes-1));w.rng=w.seed=max(seed,1);w.climate=clamp(climate,0,2);w.teams=teams;
    w.players=teams?4:clamp(players,2,4);w.humans=clamp(humans,1,w.players);w.difficulty=clamp(difficulty,0,2);
    w.uncharted=uncharted;
    generate(w);
    for(int s=0;s<w.players;++s){
        auto& t=w.tiles[w.home(s)];
        t.owner=s;t.pop=3;t.name=s;t.loyalty=83;
        t=foundingCrew(w.civ[s],t);
        for(int j:w.nearTiles(w.home(s)))if(w.tiles[j].terrain!=6&&w.tiles[j].owner<0){
            w.tiles[j].owner=s;w.tiles[j].army=1;w.tiles[j].district=w.home(s);
        }
        if(!uncharted)for(int j=0;j<w.endIndex();++j)if(w.inside(j)&&w.distance(w.home(s),j)<=5)w.tiles[j].seen|=mask(w,s);
        w.civ[s].focus=openingFocus(w,s);w.civ[s].research=s==2?Tools:s==3?Writing:Irrigation;
        notify(w,s,cityName(t)+" founded with 2 workers and 3 troops. Press F for city works.");
    }
    sight(w);
}
static bool meets(const Nation& c,int need){return need<0||c.knows(need);}
static string missing(const Nation& c,int k){return meets(c,k)?"":string("Requires ")+techs[k].name;}
static string cost(const Nation& c,int cash,int ore=0){
    if(c.money<cash)return "Need "+to_string(cash)+" credits";
    if(c.ore<ore)return "Need "+to_string(ore)+" ore";
    return "";
}
bool roadLink(const World& w,int i,int j){
    if(!w.inside(i)||!w.inside(j)||w.distance(i,j)!=1)return false;
    auto& a=w.tiles[i];auto& b=w.tiles[j];
    if(a.raid||b.raid)return false;
    return (a.road()&&(b.road()||b.pop))||(a.pop&&b.road());
}
// Transit never changes the title or lets guests end a move inside a country.
// Troops can also end a route on a closed border to review an explicit assault.
static bool passage(const World& w,int at,bool civilian){
    const auto& t=w.tiles[at];
    if(t.openLand()||t.side()==w.active||(!civilian&&w.ally(w.active,t.side())))return true;
    if(t.owner<0||t.pop||t.army||t.workers||t.settlers||!visible(w,w.active,at))return false;
    const auto& link=w.links[w.active][t.owner];
    return link.open||(!civilian&&link.war);
}
// Bucketed shortest paths, in half steps.
Routes::Routes(const World& w,int start,int range,bool worker,int stop,bool tour){
    if(!w.inside(start)||w.tiles[start].side()!=w.active||range<=0)return;
    int budget=2*min(range,N);
    std::vector<std::vector<int>> buckets(budget+1);
    // Only a long worker itinerary links ports. An actual crossing still
    // consumes the worker's entire move under the regular MoveWorker rule.
    bool ports=tour&&worker&&w.civ[w.active].knows(Sailing);
    previous[start]=start+1;
    buckets[0].push_back(start);
    for(int spent=0;spent<budget;++spent)for(int from:buckets[spent]){
        if(cost[from]!=spent)continue;
        if(from==stop)return;
        if(!passage(w,from,worker))continue;
        if(ports&&w.tiles[from].owner==w.active&&w.tiles[from].has(Harbor)){
            ports=false;
            int jump=spent+2*moveRange(w,from,Worker);
            for(int j=0;j<w.endIndex()&&jump<=budget;++j){
                if(w.tiles[j].owner!=w.active||!w.tiles[j].has(Harbor)||w.tiles[j].workers>=6)continue;
                if(previous[j]&&cost[j]<=jump)continue;
                previous[j]=from+1;cost[j]=jump;buckets[jump].push_back(j);
            }
        }
        for(int to:w.nearTiles(from)){
            if(!w.inside(to)||to==start)continue;
            const auto& next=w.tiles[to];
            // Do not let the shortest path trace coastlines or borders through fog.
            if(w.uncharted&&!visible(w,w.active,to))continue;
            if(worker&&!passage(w,to,true))continue;
            if(!visible(w,w.active,to)&&next.side()!=w.active&&!next.openLand())continue;
            if(next.terrain==6)continue;
            int step=spent+((roadLink(w,from,to)||(!worker&&next.trail))?1:2);
            if(step>budget||(previous[to]&&step>=cost[to]))continue;
            previous[to]=from+1;cost[to]=step;
            buckets[step].push_back(to);
        }
    }
}
std::vector<int> Routes::path(int end)const{
    if(end<0||end>=N||!previous[end]||previous[end]==end+1)return {};
    std::vector<int> path;
    for(int i=end;;i=previous[i]-1){
        path.push_back(i);
        if(previous[i]==i+1)break;
    }
    std::reverse(path.begin(),path.end());return path;
}
std::vector<int> marchPath(const World& w,int a,int b,int range,bool worker){
    if(!w.inside(a)||!w.inside(b)||w.distance(a,b)>range*2)return {};
    return Routes(w,a,range,worker,b).path(b);
}
int roadPrice(const World& w,const std::vector<int>& path){
    int price=0;
    for(int i:path)if(!w.tiles[i].pop&&!w.tiles[i].road())price+=8;
    return price;
}
static void buildRoad(Tile& t){
    if(t.pop||t.road())return;
    if(t.improvement==NoWork)t.improvement=Road;
    else t.paved=true;
}
static int advocates(const World& w,int s){
    int n=0;for(int i=0;i<w.players;++i)if(!w.ally(i,s)&&w.links[s][i].peace&&w.links[s][i].trade&&towns(w,i))++n;
    return n;
}
int activeBuildings(const World& w,int s,int project){
    int n=0;
    for(auto& t:w.tiles)n+=t.owner==s&&t.pop&&!t.damage&&t.has(project);
    return n;
}
int capitalsHeld(const World& w,int side){
    int held=0;
    for(int j=0;j<w.players;++j){
        const auto& seat=w.tiles[w.home(j)];
        held+=seat.pop&&w.ally(side,seat.owner);
    }
    return held;
}
#include "outcomes.inl"
int queuedProject(const Tile& t,int slot){
    if(!slot)return t.project;
    return slot>0&&slot<=int(t.pending.size())?t.pending[slot-1]:Idle;
}
int queueSize(const Tile& t){
    int n=0;
    while(queuedProject(t,n)!=Idle)++n;
    return n;
}
static string projectRequirements(const World& w,int i,int p,bool existing=false){
    const auto& t=w.tiles[i];
    if(p<=Idle||p>=Projects)return "Choose a project";
    if(t.has(p))return "Already built";
    if(isShip(p)&&!existing){
        bool water=false;
        for(int j:w.nearTiles(i))if(w.tiles[j].terrain==6)water=true;
        if(!water)return "Shipyard needs adjacent sea";
    }
    if(!existing&&(p==Marines||p==TorpedoBomber)&&!t.has(DeepHarbor)&&!coast(w,i))return "Needs a coastal Harbor";
    // Existing pre-tier campaigns may have standalone buildings or orders.
    int need=projectPrerequisite(p);
    if(need&&!t.has(need)&&(!existing||p>Factory))return string("Build ")+projects[need].name+" first";
    int extra=p==Marines||p==TorpedoBomber?DeepHarbor:p==Paratroops?Airbase:p==Walkers?Grid:p==Carrier?AirCommand:Idle;
    if(extra&&!t.has(extra))return string("Build ")+projects[extra].name+" first";
    if((p==Harbor||(!existing&&(p==DeepHarbor||p==NavalStation)))&&!coast(w,i))return "Coastal cities only";
    const auto& c=w.civ[t.owner];
    if(p>=Station&&p<=Colony&&c.stage!=p-Station){
        if(c.stage>p-Station)return "Stage complete";
        return string("Build ")+projects[Station+c.stage].name+" first";
    }
    auto research=missing(c,projects[p].need);
    if(!research.empty())return research;
    int population=projectPopulation(p);
    if(!existing&&t.pop<population&&citySupport(w,i).source[p]<0)
        return "Population "+to_string(t.pop)+"/"+to_string(population)+" or trade";
    return "";
}
#include "mobilization.inl"
bool validProduction(const World& w){
    // Loading can happen mid-repair or with a full garrison. Check permanent
    // requirements only. Ore for an ordered ship has already been reserved.
    std::array<bool,Players> space{};
    for(int i=0;i<w.endIndex();++i){
        const auto& t=w.tiles[i];
        bool gap=false;
        uint64_t unique=0;
        for(int slot=0;slot<=int(t.pending.size());++slot){
            int p=queuedProject(t,slot);
            if(!p){gap=true;continue;}
            if(gap||!t.pop||t.owner<0||t.owner>=w.players||!projectRequirements(w,i,p,true).empty())return false;
            if(trainedKind(p)>=0||p>=PatrolBoat)continue;
            if(unique&buildingBit(p))return false;
            unique|=buildingBit(p);
            if(p>=Station&&p<=Colony){
                auto& ordered=space[t.owner];
                if(ordered)return false;
                ordered=true;
            }
        }
        if(t.works<0||t.works>workCost(w,t.project))return false;
    }
    return true;
}
static string productionCheck(const World& w,int i,int p,bool append){
    if(w.winner!=-1)return "Campaign complete";
    if(!w.inside(i)||w.tiles[i].owner!=w.active||!w.tiles[i].pop)return "Select your city";
    const auto& t=w.tiles[i];
    if(!append&&t.pending.front())return "Edit the queue first";
    if(t.damage)return "Repair the city first";
    auto error=projectRequirements(w,i,p);if(!error.empty())return error;
    int k=trainedKind(p);
    if(p==Fighters||p==Bombers){
        int used=p==Fighters?t.fighters:t.bombers;
        if(append)for(int n=0;n<queueSize(t);++n)used+=queuedProject(t,n)==p;
        if(used>=hangarCapacity(t))return t.has(AirCommand)?"Hangar full":"Expand to Air command";
    }
    if(p>=Spotter){
        int used=0;
        for(int n:t.planes)used+=n;
        if(append)for(int n=0;n<queueSize(t);++n)used+=queuedProject(t,n)>=Spotter;
        if(used>=utilityBays(t))return "Utility hangar full";
    }
    if(append&&k<0&&p<PatrolBoat){
        for(int slot=0;slot<queueSize(t);++slot)if(queuedProject(t,slot)==p)return "Already queued";
    }
    if(append&&queueSize(t)>int(t.pending.size()))return "Queue full";
    if(k>=0&&(!append||(!t.project&&k>=Worker))&&!room(w,t,k))return k>=Worker?"Six civilians of this kind here already":"Move troops out first";
    if(p>=Station&&p<=Colony){
        for(const auto& q:w.tiles)if(&q!=&t&&q.owner==w.active){
            if(q.project==p||std::find(q.pending.begin(),q.pending.end(),p)!=q.pending.end())return "In progress elsewhere";
        }
        if(p==Colony&&t.project!=Colony&&w.civ[w.active].ore<40)return "Reserve 40 ore to start";
    }
    return "";
}
string queueCheck(const World& w,int i,int p){return productionCheck(w,i,p,true);}
string enqueue(World& w,int i,int p){
    auto error=queueCheck(w,i,p);if(!error.empty())return error;
    auto& t=w.tiles[i];
    if(p==Colony)w.civ[w.active].ore-=40;
    if(!t.project){t.project=p;t.works=0;}
    else t.pending[queueSize(t)-1]=p;
    return "";
}
static void removeProject(Tile& t,int slot){
    if(!slot){t.project=t.pending.front();t.works=0;}
    for(int j=max(0,slot-1);j+1<int(t.pending.size());++j)t.pending[j]=t.pending[j+1];
    t.pending.back()=Idle;
}
string cancelProject(World& w,int i,int slot){
    if(w.winner!=-1)return "Campaign complete";
    if(!w.inside(i)||w.tiles[i].owner!=w.active||!w.tiles[i].pop)return "Select your city";
    auto& t=w.tiles[i];
    int p=queuedProject(t,slot);
    if(!p)return "Choose a queued project";
    if(p==Colony)w.civ[w.active].ore+=40;
    removeProject(t,slot);
    return "";
}
int queuedTech(const Nation& c,int slot){
    if(!slot)return c.research;
    return slot>0&&slot<=int(c.researchQueue.size())?c.researchQueue[slot-1]:-1;
}
int researchSize(const Nation& c){
    int n=0;
    while(queuedTech(c,n)>=0)++n;
    return n;
}
static int researchNeed(const Nation& c,int k){
    if(k==Stars&&!c.knows(Rocketry))return Rocketry;
    return meets(c,techs[k].need)?-1:techs[k].need;
}
// Evaluate each choice against discoveries projected from earlier slots only.
// The real tech mask changes only when the turn awards a discovery.
static string researchError(Nation plan){
    bool gap=false;
    for(int slot=0;slot<=int(plan.researchQueue.size());++slot){
        int k=queuedTech(plan,slot);
        if(k==-1){gap=true;continue;}
        if(gap||k<0||k>=TechCount)return "Invalid research queue";
        if(plan.knows(k))return "Already queued or discovered";
        int need=researchNeed(plan,k);
        if(need>=0)return string(techs[k].name)+" needs "+techs[need].name;
        plan.tech|=1<<k;
    }
    return "";
}
bool validResearch(const Nation& c){return researchError(c).empty();}
static string researchCheck(const World& w,int k,bool append){
    if(w.winner!=-1)return "Campaign complete";
    auto plan=w.civ[w.active];
    if(k<0||k>=TechCount)return "Choose a technology";
    if(plan.knows(k))return "Already discovered";
    int n=researchSize(plan);
    for(int slot=0;slot<n;++slot)if(queuedTech(plan,slot)==k)return "Already queued";
    if(append&&n){
        if(n>int(plan.researchQueue.size()))return "Research queue full";
        plan.researchQueue[n-1]=k;
    }else plan.research=k;
    return researchError(plan);
}
string queueTechCheck(const World& w,int k){return researchCheck(w,k,true);}
string enqueueTech(World& w,int k){
    auto error=queueTechCheck(w,k);
    if(!error.empty())return error;
    auto& c=w.civ[w.active];
    int n=researchSize(c);
    if(!n)c.research=k;
    else c.researchQueue[n-1]=k;
    return "";
}
static void removeTech(Nation& c,int slot){
    const int previous=c.research;
    if(!slot)c.research=c.researchQueue.front();
    for(int j=max(0,slot-1);j+1<int(c.researchQueue.size());++j)c.researchQueue[j]=c.researchQueue[j+1];
    c.researchQueue.back()=-1;
    // A canceled sole choice must not immediately reselect itself.
    if(c.research<0)for(int k=0;k<TechCount;++k){
        if(k!=previous&&!c.knows(k)&&researchNeed(c,k)<0){c.research=k;break;}
    }
}
string cancelTech(World& w,int slot){
    if(w.winner!=-1)return "Campaign complete";
    auto& c=w.civ[w.active];
    if(queuedTech(c,slot)<0)return "Choose queued research";
    auto plan=c;
    removeTech(plan,slot);
    if(plan.research<0)return "Only one technology remains";
    auto error=researchError(plan);
    if(!error.empty())return error;
    c=plan;
    return "";
}
#include "city_land.inl"
#include "naval.inl"
#include "sorties.inl"
string check(const World& w,Action request,int i,int j,int kind,const Routes* preview){
    Action a=baseOrder(request);
    const int s=w.active;auto& c=w.civ[s];
    if(w.winner!=-1)return "Campaign complete";
    if(i<0||i>=N||j<0||j>=N)return "Choose a target";
    if(usesCivicOrder(request)&&!w.ap)return "No civic orders left. You can still move ready units.";
    if(a==Research)return researchCheck(w,i,false);
    if(a==Government||a==Belief||a==Taxes){
        int old=a==Taxes?c.tax:a==Belief?c.faith:c.govt;
        if(i>(a==Taxes?2:3)||i==old)return "Current policy";
        return a==Taxes?"":missing(c,a==Government?Philosophy:Writing);
    }
    if((a>=Trade&&a<=Sabotage)||a==DeclareWar||a==OpenBorders||a==DeclineOffer){
        if(!w.met(s,i))return "Meet this nation first";
        if(i==s||!towns(w,i))return "No foreign capital";
        const auto& link=w.links[s][i];
        if(a!=Aid&&w.ally(i,s))return "Permanent ally";
        const int incoming=w.links[i][s].offer;
        if(a==DeclareWar)return link.war?"Already at war":link.peace?"Peace pact active":"";
        if(a==DeclineOffer)return incoming||link.offer?"":"No proposal";
        if(a==Trade||a==Peace||a==OpenBorders){
            if(a!=Peace&&link.war)return "Make peace before reopening trade";
            if(a==Peace&&link.war){
                int elapsed=w.round-link.warStart;
                if(elapsed<truceDelay)return "Talks open in round "+to_string(link.warStart+truceDelay);
                if(w.links[i][s].offer==2)return ""; // The other side has already agreed.
                if(link.offer==2)return "Truce proposed";
                if(!w.human(i)&&elapsed<warFatigue&&link.opinion<truceOpinion)
                    return "Improve opinion to -10 or wait until round "+to_string(link.warStart+warFatigue);
                return "";
            }
            if(link.embargo)return "Under embargo";
            if(a==Peace&&!c.knows(Philosophy)&&incoming!=2)return "Requires Philosophy";
            if(a==Trade?link.trade:a==Peace?link.peace:link.open)return "Treaty active";
            int terms=a==Trade?1:a==Peace?2:3;
            if(incoming==terms)return "";
            if(w.human(i)&&link.offer==terms)return "Proposal sent";
            if(!w.human(i)&&link.opinion<(a==Peace?3:a==Trade?-10:0))return "Send aid to improve relations";
            return "";
        }
        if(a==Aid)return cost(c,35);
        if(a==Sanction)return link.embargo||link.peace?"Wait for agreements to end":"";
        if(!c.knows(Computing))return "Requires Computing";
        if(a==Spy)return link.intel?"Intelligence active":cost(c,45);
        return !link.intel?"Gather intelligence first":link.peace?"Peace pact active":cost(c,55);
    }
    auto& t=w.tiles[i];auto& b=w.tiles[j];
    if(!w.inside(i))return "Outside this world";
    if(a==Survey){
        if(!c.knows(Writing))return "Requires Writing";
        if(!(t.seen&(1<<s)))return "Explore closer first";
        return cost(c,8);
    }
    if(a==BuyLand||a==InfluenceLand){
        if(!visible(w,s,i))return "Scout the tile first";
        if(t.owner>=0||t.pop)return "Select unclaimed land or coastal water";
        if((t.army||t.workers||t.settlers)&&t.camp!=s)return "Another army holds this ground";
        bool frontier=t.camp==s;
        for(int k:w.nearTiles(i))if(w.tiles[k].owner==s&&w.tiles[k].terrain!=6)frontier=true;
        if(!frontier)return "Choose a border tile or send troops first";
        if(a==BuyLand)return cost(c,12);
        return c.culture>=10?"":"Need 10 culture";
    }
    if(t.terrain==6)return "Work the water from a neighboring shore";
    bool fieldOrder=a==March||a==AdvanceLine||a==Assault||a==Delegate||a==Rally||a==MoveWorker||a==MoveSettler||a==Improve||a==Assist||a==Special;
    if(t.owner!=s&&!(fieldOrder&&t.camp==s))return "Select your territory first";
    if(a==Special)return tacticalCheck(w,i,j,kind);
    if(a==SendFood){
        if(!connected(w,i,j))return "Connect your cities by land or active ports first";
        if(t.food<5)return "Need 5 stored food";
        if(b.food+5>growth(b)&&b.pop>=capacity(b))return "Destination needs housing";
        return "";
    }
    if(a==Improve||a==Assist){
        if(!t.workers)return "Send a worker here";
        if(!buildsLeft(t))return "All three builds used per worker";
        int site=a==Assist?j:kind<0?i:kind;
        if(!w.inside(site)||w.distance(i,site)>1)return "Workers can reach their tile and its neighbors";
        if(a==Improve)return siteRule(w,site,j);
        if(b.owner==s&&inWarMode(w,b))return "City construction paused by War mode";
        if(b.owner!=s||!b.pop||b.damage||b.project<=Idle||(b.project>=Army&&b.project<WarCollege)||b.project>=PatrolBoat)return "Start a city building first";
        return "";
    }
    if(a==AdvanceLine||a==March||a==MoveWorker||a==MoveSettler||a==Pave||a==Assault||a==Delegate||a==Convert){
        if(!w.inside(j))return "Outside this world";
        if(w.uncharted&&!visible(w,s,j))return "Scout the target first";
        if(i==j||b.terrain==6)return "Choose another land hex";
        if(a==Convert){
            if(!visible(w,s,j))return "Scout the target first";
            if(!t.has(Temple)||t.damage)return "Requires an active sanctuary";
            if(w.distance(i,j)>3||b.owner<0||w.ally(s,b.owner))return "Rival land within 3 hexes";
            if(b.pop&&towns(w,b.owner)<=1)return "Last city resists conversion";
            if(b.wallHit)return "Besieged city must have time to respond";
            if(w.links[s][b.owner].peace)return "Peace pact active";
            return c.culture>=10?"":"Need 10 culture";
        }
        bool worker=a==MoveWorker||a==MoveSettler||a==Pave;
        int civilian=a==MoveSettler?Settler:Worker;
        if(worker){
            if(!deployable(t,civilian))return string("No ready ")+unitNames[civilian]+" here";
            if(troops(b,civilian)>=6)return "Civilian limit reached";
        }else{
            if(kind< -1||kind>=Worker)return "Select military units";
            if(!deployable(t,kind))return (kind<0?t.army:troops(t,kind))?
                "These troops have already moved this turn":"No troops selected here";
            if(!sentCount(t,kind,request))return "Release Ctrl to move the last guard";
        }
        if(worker||a==March){
            if(worker&&b.side()!=s&&!b.openLand())return "Stop outside foreign land. D negotiates passage.";
            if(a==March&&b.owner!=s){
                if(!b.openLand()&&!visible(w,s,j))return "Scout the target first";
                if(b.camp!=s&&!b.openLand())return "Another nation holds this tile";
            }
            if(a==March&&b.army>=armyLimit(w,s))return "Army full ("+to_string(armyLimit(w,s))+"). Split off troops first";
            if(a!=Pave&&c.knows(Sailing)&&t.has(Harbor)&&b.has(Harbor))return "";
        }else{
            if(!visible(w,s,j))return "Scout the target first";
            if(a==AdvanceLine){
                if(!b.openLand())return "Territory already occupied";
            }else{
                if(w.ally(s,b.side()))return b.side()==s?"Already yours":"Permanent ally";
                if(b.openLand())return "Choose rival territory";
                if(b.side()>=0&&w.links[s][b.side()].peace)return "Peace pact active for "+to_string(w.links[s][b.side()].peace)+" rounds";
                if(b.pop){
                    if(b.wallHit)return "Walls held. Wait for the city's turn to end";
                    if(wallLayers(b)&&a==Delegate)return "Breach the walls before delegating";
                    auto attackers=column(t,kind,request,armyLimit(w,s));
                    if(count(attackers)==attackers[Ram]+attackers[Walker])return "Siege units need an escort to occupy a city";
                }
                if(!b.army&&a==Delegate)return "No defenders. Occupy without a general";
            }
        }
        if(a==Pave||w.distance(i,j)>1){
            int range=moveRange(w,i,worker?Worker:kind,request);
            if(!preview&&w.distance(i,j)>2*range)return "Out of reach. Move closer or use linked roads";
            std::vector<int> path;
            bool reached=preview?preview->previous[j]!=0:!(path=marchPath(w,i,j,range,worker)).empty();
            if(!reached)return "No clear route. Move closer, scout or negotiate passage (D).";
            if(a==AdvanceLine){
                if(preview)path=preview->path(j);
                for(int h:path)if(w.tiles[h].owner!=s&&!visible(w,s,h))return "Survey the route before buying distant land";
            }
            if(a==Pave){
                if(preview)path=preview->path(j);
                int price=roadPrice(w,path);
                for(int h:path)if(w.tiles[h].owner!=s)return "Pave on owned land only";
                if(builder(t,price/8,true)<0)return "One worker needs one build per new road section";
                if(!price)return "Route already paved. Release Shift to move";
                for(int k:path)if(w.tiles[k].disaster&&!w.tiles[k].pop&&!w.tiles[k].road())return "Storm on road site";
                return cost(c,price);
            }
        }
        return a==AdvanceLine||a==Delegate?cost(c,12):"";
    }
    if(a==Rally){
        if(t.army>=armyLimit(w,s))return "Garrison full";
        for(int n:w.nearTiles(i))if(w.tiles[n].side()==s&&sentCount(w.tiles[n],-1,MarchReserve))return "";
        return "No adjacent reserves";
    }
    if(a==Settle){
        if(t.pop)return "Already settled";
        if(!t.settlers)return "Train a settler and send it here first";
        for(int n=0;n<w.endIndex();++n)if(w.tiles[n].pop&&w.distance(i,n)<3)return "Cities need 3 hexes of separation";
        return "";
    }
    if(!t.pop)return "Select a city";
    if(a==Workforce&&c.mobilized)return "War mode manages city jobs. F6 to restore civilian jobs";
    if(a==Workforce)return j>4||t.jobs==j?"Current assignment":"";
    if(a==Build)return productionCheck(w,i,j,false);
    if(a==Rush){
        int project=activeProject(w,t);
        int k=trainedKind(project);
        if(k>=0&&!room(w,t,k))return "Make space in this city first";
        if(isShip(project)&&launchWater(w,i)<0)return "Clear adjacent friendly water first";
        return !project||t.damage?"No active project":cost(c,price(w,t));
    }
    if(a==Muster)return !room(w,t,Infantry)?"Garrison full":cost(c,24,3);
    if(a==Festival)return t.loyalty>=100?"Loyalty at maximum":cost(c,16);
    if(a==Repair)return t.damage?cost(c,12):"No damage";
    return "Unknown order";
}
// Tenths of a strength point. A counter bonus is capped by targets present,
// so one archer cannot make an entire enemy cavalry stack stronger.
// Only one prepared defense is consumed per assault. Preview and resolution
// must choose the same one, including mixed charges.
static int response(const Tile& b,const Ranks& attacking,const Ranks& defending){
    if((b.reactions&(1<<AntiTank))&&defending[AntiTank]&&(attacking[Tank]||attacking[Walker]||attacking[Car]))return AntiTank;
    if((b.reactions&(1<<Spear))&&defending[Spear]&&attacking[Cavalry])return Spear;
    if((b.reactions&(1<<Rifle))&&defending[Rifle]&&count(attacking))return Rifle;
    return -1;
}
static int power(const Ranks& own,const Ranks& foe,const Tile& field,bool attack){
    bool rough=field.terrain==1||field.terrain==2;
    int base=0;
    for(int k=0;k<Worker;++k)base+=own[k]*(attack?unitAttack[k]:unitDefense[k]);
    int riders=2*min(own[Scout],foe[Ranger]+foe[Gun]);
    int archers=min(own[Ranger],foe[Infantry])+(rough?2*own[Ranger]:0);
    int armor=min(own[Tank],foe[Ranger])-(rough?3*own[Tank]:0);
    int guns=5*min(own[Gun],foe[Tank])+(attack&&field.pop?5*own[Gun]:0);
    if(attack){
        int react=response(field,own,foe);
        if(react==AntiTank)armor-=min(own[Tank],foe[Ranger]);
        if(field.terrain==0||field.terrain==3){
            int cavalry=own[Cavalry]-(react==Spear);
            riders+=2*min(cavalry,foe[Ranger]+foe[Gun]+foe[Rocket]);
        }
    }
    return base+riders+archers+armor+guns;
}
Tile foundingCrew(const Nation& nation,Tile site){
    // Fill vacancies only. A worker who came with the settler keeps spent builds.
    while(site.workers<2)site.builds[site.workers++]=0;
    // Rank distinct unlocked types by combined attack and defense on this ground.
    // No assumed enemy, siege target or veteran bonus. Ties follow roster order.
    Tile field;
    field.terrain=site.terrain;
    while(site.army<3){
        int best=-1,score=-1;
        for(int k=0;k<=Gun;++k){
            if(troops(site,k)||!meets(nation,projects[training[k]].need))continue;
            Ranks one{};
            one[k]=1;
            int rating=power(one,{},field,true)+power(one,{},field,false);
            if(rating>score){best=k;score=rating;}
        }
        if(best<0)break;
        ++site.army;
        if(best!=Infantry)++site.specialists[best-1];
    }
    return site;
}
static int trained(int strength,bool active){
    return active?strength+max(1,(strength+2)/5):strength;
}
static int attackPower(const World& w,const Tile& t,const Ranks& force,const Ranks& defenders,const Tile& field,bool readyOnly){
    const Nation independent;
    const auto& c=t.side()<0?independent:w.civ[t.side()];
    int base=power(force,defenders,field,true);
    int bonus=20*c.knows(Steel)+20*c.knows(Engines)+20*(c.govt==3)+veteranPercent(t.veteran);
    int strength=max(1,(base*(100+bonus)+50)/100);
    return trained(strength,(t.traits&Vanguard)!=0)+ground(t).attack+(hasGeneral(w,t)&&count(force)==12)
           +count(graduatesIn(t,force,readyOnly))+homePride(t)+veteranAttack(t.veteran);
}
static int defensePower(const World& w,const Tile& t,const Ranks& force,const Ranks& attackers,bool terrain){
    int base=power(force,attackers,terrain?t:Tile{},false);
    if(terrain)base+=min(3,t.pop)+t.guard+(t.fortified?2:0)+(t.has(Fort)&&!t.damage?4:0)+ground(t).defense;
    if(terrain&&!t.damage)base+=3*t.has(Bastion)+4*t.has(Citadel)+t.has(Barracks)+2*t.has(Garrison);
    if(terrain){
        int react=response(t,attackers,force);
        if(react>=0)base+=react==AntiTank?4:3;
        if(t.pop&&!t.damage&&count(attackers)>attackers[Ram]+attackers[Walker]){
            int walls=4*t.has(Fort)+3*t.has(Bastion)+4*t.has(Citadel);
            base-=min(walls,attackers[Walker]?6:attackers[Ram]?4:0);
        }
    }
    int bonus=veteranPercent(t.veteran)+(t.side()>=0&&w.civ[t.side()].knows(Steel)?20:0);
    int strength=max(1,(base*(100+bonus)+50)/100);
    return trained(strength,(t.traits&Bulwark)!=0)+hasGeneral(w,t)+count(graduatesIn(t,force,false))+homePride(t)+veteranDefense(t.veteran);
}
// Legacy armies retain excess troops in reserve, with only one full
// formation providing field power or leaving the hex per order.
static Ranks formation(const World& w,const Tile& t){
    return portion(lineup(t),armyLimit(w,t.side()));
}
int fieldAttack(const World& w,const Tile& t){
    return t.army?attackPower(w,t,formation(w,t),{},Tile{},false):0;
}
int fieldDefense(const World& w,const Tile& t){
    return t.army?defensePower(w,t,formation(w,t),{},false):0;
}
int positionDefense(const World& w,const Tile& t){
    return t.army?defensePower(w,t,formation(w,t),{},true):0;
}
Tile reinforcement(const World& w,int from,int to,int kind,Action request){
    Tile departure=w.tiles[from],arrival=w.tiles[to];
    transfer(w,departure,arrival,kind,request);
    if(arrival.owner<0)arrival.camp=w.active;
    return arrival;
}
Fight forecast(const World& w,int from,int to,int kind,bool reserve,bool one,bool boostDefense){
    const auto& a=w.tiles[from];
    Tile b=w.tiles[to];
    if(boostDefense){
        if(b.army)b.guard=min(10,b.guard+5);
        else if(b.pop)b.army=2;
    }
    auto attackers=column(a,kind,reserve?AssaultReserve:one?AssaultOne:Assault,armyLimit(w,w.active));
    auto defenders=formation(w,b);
    int atk=attackPower(w,a,attackers,defenders,b,true);
    if(wallHolds(b))return {from,to,atk,b.army?defensePower(w,b,defenders,attackers,true):0,0,kind,reserve,one};
    if(!b.army)return {from,to,atk,0,100,kind,reserve,one};
    int def=defensePower(w,b,defenders,attackers,true);
    return {from,to,atk,def,clamp(int(100.*atk*atk/(double(atk)*atk+double(def)*def)),3,97),kind,reserve,one};
}
// A district's city protects its own fields and fisheries, even if
// the centre of a disaster lies in a neighboring nation.
static int disasterLimit(const World& w,int i){
    const auto& field=w.tiles[i];
    if(field.owner<0)return 3;
    int city=field.pop?i:field.district>=0?field.district:closestCity(w,i,field.owner);
    if(city<0||w.tiles[city].owner!=field.owner)return 3;
    const auto& t=w.tiles[city];
    return t.has(WeatherNet)?0:t.has(Shelter)?1:3;
}
static void protectDistricts(World& w,int side){
    for(int i=0;i<w.endIndex();++i){
        auto& t=w.tiles[i];
        if(t.owner==side&&t.disaster)t.disaster=min(t.disaster,disasterLimit(w,i));
    }
}
static void take(World& w,int i,int s){
    bool automate=w.tiles[i].pop&&s>=0&&allWorkersAuto(w,s);
    auto& t=w.tiles[i];int old=t.owner;t.owner=s;t.camp=-1;t.ready=-1;t.influence=0;t.pressure=-1;t.veteran=t.traits=0;
    t.wallHit=false;t.wallLoss=wallTier(t);t.cultural=false;
    t.warProject=Idle;t.warWorks=0;
    t.built&=~buildingBit(WarCollege);
    t.fighters=t.bombers=t.fightersUsed=t.bombersUsed=0;t.intercepted=false;
    t.planes={};t.planesUsed={};t.reactions=t.radarBoost=t.reload=t.raid=0;
    t.aaSpent=t.jammed=t.supplied=false;
    t.guard=t.fortified=t.exploring=0;t.autoWorkers=automate;t.district=-1;
    t.held[Worker]=t.held[Settler]=0;
    if(s<0){t.workers=t.settlers=0;t.builds={};}
    else {t.moved[Worker]=t.workers;t.moved[Settler]=t.settlers;t.builds.fill(0);
        for(int k=0;k<t.workers;++k)t.builds[k]=3;
        if(!t.pop)t.district=closestCity(w,i,s);
    }
    if(t.pop)for(int j=0;j<w.endIndex();++j)if(w.tiles[j].district==i){
        auto& field=w.tiles[j];
        if(field.terrain==6){field.cultural=false;field.mine=field.mineParent=-1;field.raid=0;}
        if(field.terrain!=6)field.district=closestCity(w,j,old);
        else if(s>=0)field.owner=s;
        else {field.owner=field.district=-1;field.improvement=NoWork;}
    }
    if(s>=0)protectDistricts(w,s);
    if(t.pop&&old>=0)protectDistricts(w,old);
    if(t.pop){t.loyalty=43;t.governor=false;t.project=Idle;t.pending={};t.works=0;t.damage=2;}
    if(old>=0&&!towns(w,old)){
        if(t.pop&&s>=0){
            auto& defeated=w.civ[old];
            defeated.lostRound=w.round;defeated.lostTo=s;defeated.lostCity=i;
        }
        for(auto& b:w.tiles)if(b.ship==old)clearVessel(w,b);
        for(auto& b:w.tiles)if(b.side()==old){
            retain(b,0);b.owner=-1;b.cultural=false;b.camp=-1;b.workers=b.settlers=b.guard=b.fortified=b.exploring=0;
            b.ready=-1;b.district=-1;b.builds={};if(b.terrain==6)b.improvement=NoWork;
        }
        for(int j=0;j<w.players;++j)w.links[old][j]=w.links[j][old]={};
        news(w,old,string(nations[old])+" has lost its last city.");
    }
    sight(w);
}
static int recovered(const Tile& t,int before,int survivors){
    return (t.traits&Medics)&&survivors>0?survivors+(before-survivors+3)/4:survivors;
}
std::string civilianNames(const Tile& t){
    string result;
    if(t.workers)result=to_string(t.workers)+(t.workers==1?" worker":" workers");
    if(t.workers&&t.settlers)result+=" and ";
    if(t.settlers)result+=to_string(t.settlers)+(t.settlers==1?" settler":" settlers");
    return result;
}
static void recordVictory(World& w,int i,int previous){
    auto& t=w.tiles[i];
    if(previous>=maxVeteranRank)return;
    t.veteran=previous+1;
    string gain="Rank "+to_string(t.veteran)+" on hex "+to_string(w.hexNumber(i))+". ";
    if(t.veteran<=3)gain+="Press E to choose a trait.";
    else if(t.veteran==5)gain+="Milestone! +1 attack.";
    else if(t.veteran==7)gain+="Milestone! +1 defense.";
    else if(t.veteran==maxVeteranRank)gain+="Maximum rank! +1 attack and defense.";
    else gain+="Training now adds "+to_string(veteranPercent(t.veteran))+"% attack and defense.";
    notify(w,t.side(),gain);
}
void battleResult(World& w,Fight f,bool won,int survivors,int damage){
    Action request=f.reserve?AssaultReserve:f.one?AssaultOne:Assault;
    if(!check(w,request,f.from,f.to,f.kind).empty())return;
    auto& a=w.tiles[f.from];auto& b=w.tiles[f.to];
    // A siege order is resolved on the campaign map, never by a tactical result.
    if(wallHolds(b))return;
    auto sent=column(a,f.kind,request,armyLimit(w,w.active));
    int react=response(b,sent,formation(w,b));
    if(react>=0)b.reactions&=~(1<<react);
    bool exposed=!b.army;
    if(exposed){won=true;survivors=100;damage=0;}
    int s=w.active,d=b.side(),forces=count(sent);
    int remaining=max(won?1:0,(forces*clamp(survivors,0,100)+(won&&survivors>=90?50:0))/100);
    remaining=recovered(a,forces,remaining);
    if(d>=0)hostilities(w,s,d);
    string place=b.pop?cityName(b):string(terrainNames[b.terrain])+" "+to_string(w.hexNumber(f.to));
    if(b.pop&&!exposed&&(won||damage>=50)){b.pop=max(1,b.pop-1);b.damage=2;b.loyalty=max(5,b.loyalty-10);}
    auto grads=depart(a,sent);
    auto survivorsByType=portion(sent,remaining);
    if(won){
        int rank=a.veteran;
        retain(b,0);arrive(b,survivorsByType,grads);
        // Newly captured civilians are exhausted in take().
        if(!a.army&&!a.workers&&!a.settlers)a.camp=-1;
        take(w,f.to,s);b.veteran=rank;b.traits=a.traits;
    }else{
        arrive(a,survivorsByType,grads);
        retain(b,recovered(b,b.army,max(1,b.army*(100-clamp(damage,0,100))/100)));
        b.exploring=0;
        if(!a.army&&!a.workers&&!a.settlers)a.camp=-1;
        sight(w);
    }
    if(!a.army)a.veteran=a.traits=a.guard=0;
    if(a.ready>=0&&!troops(a,a.ready))a.ready=-1;
    if(b.ready>=0&&!troops(b,b.ready))b.ready=-1;
    if(won&&(b.workers||b.settlers)){
        string who=civilianNames(b);
        notify(w,s,"Captured "+who+" at "+place+". Ready next turn.");
        notify(w,d,string(nations[s])+" captured "+who+" at "+place+".");
    }else{
        notify(w,s,exposed?"Occupied "+place+" unopposed.":string(won?"Secured ":"Repelled at ")+place+". "+to_string(forces-remaining)+" troops lost.");
        notify(w,d,exposed?"Unguarded "+place+" fell to "+nations[s]+".":string(won?"Lost ":"Held ")+place+" against "+nations[s]+".");
    }
    if(!exposed)recordVictory(w,f.to,b.veteran);
    victory(w,s);
}
static void deployMilitary(Tile& t,int k,int n){
    t.army+=n;t.exploring&=~(1<<k);
    if(k>Infantry)t.specialists[k-1]+=n;
    if(t.has(WarCollege))t.graduates[k]+=n;
}
static void complete(World& w,Tile& t){
    int s=t.owner,id=t.project;auto& c=w.civ[s];
    if(!id)return;
    if(id==Fighters||id==Bombers){
        int& planes=id==Fighters?t.fighters:t.bombers;
        if(planes>=hangarCapacity(t)){t.works=workCost(w,id);return;}
        ++planes;removeProject(t,0);
        notify(w,s,cityName(t)+" deployed a "+projects[id].name+".");return;
    }
    if(id>=Spotter){
        int used=0;for(int n:t.planes)used+=n;
        if(used>=utilityBays(t)){t.works=workCost(w,id);return;}
        ++t.planes[id-Spotter];removeProject(t,0);
        notify(w,s,cityName(t)+" deployed a "+projects[id].name+".");return;
    }
    if(isShip(id)){
        int j=launchWater(w,int(&t-w.tiles.data()));
        if(j<0){
            t.works=workCost(w,id);
            notify(w,s,cityName(t)+" "+projects[id].name+" waiting for clear water.");return;
        }
        auto& sea=w.tiles[j];sea.ship=s;sea.vessel=id;sea.hull=hullMax(id);sea.sailed=false;
        removeProject(t,0);sight(w);
        notify(w,s,cityName(t)+" launched a "+projects[id].name+" at hex "+to_string(w.hexNumber(j))+".");return;
    }
    int k=trainedKind(id);
    if(k>=0){
        if(!room(w,t,k)){
            t.works=projects[id].cost;
            notify(w,s,cityName(t)+" training on hold. Move units out.");return;
        }
        int n=batch(w,s,k);
        if(k==Worker)t.workers+=n;
        else if(k==Settler)t.settlers+=n;
        else deployMilitary(t,k,n);
        removeProject(t,0);t.ready=k;
        notify(w,s,cityName(t)+" deployed "+to_string(n)+" "+(n==1?singleNames[k]:unitNames[k])+".");
        return;
    }
    if(id>=Station&&id<=Colony){
        ++c.stage;
        if(id==Colony)news(w,s,string(nations[s])+" launched a colony ship. Control of its original capital guides the flight.");
        else news(w,s,string(nations[s])+" completed "+projects[id].name+".");
    }else{
        t.built|=buildingBit(id);
        if(id==WarCollege)c.officers=true;
        if(id==Shelter||id==WeatherNet)protectDistricts(w,s);
    }
    removeProject(t,0);
    notify(w,s,cityName(t)+" completed "+projects[id].name+".");
}
string act(World& w,Action request,int i,int j,int kind){
    auto error=check(w,request,i,j,kind);if(!error.empty())return error;
    Action a=baseOrder(request);
    int s=w.active;auto& c=w.civ[s];auto& t=w.tiles[i];auto& b=w.tiles[j];
    if(a==Assault||a==Delegate){
        if(wallLayers(b)>0){
            // Spend just the ordered column, keeping its soldiers at their origin.
            // The defender owns the cooldown, even if several nations attack.
            auto sent=column(t,kind,request,armyLimit(w,s));
            auto grads=depart(t,sent);
            arrive(t,sent,grads);
            hostilities(w,s,b.owner);
            ++b.wallLoss;b.wallHit=true;
            const string status=wallLayers(b)?to_string(wallLayers(b))+" layers left.":"Last layer breached.";
            notify(w,s,"Siege of "+cityName(b)+". "+status+" Troops stayed in place.");
            notify(w,b.owner,cityName(b)+" held against "+nations[s]+". "+status+" Reinforce now.");
            return "";
        }
        Fight f=forecast(w,i,j,kind,reserveOrder(request),singleOrder(request));bool paid=a==Delegate;
        if(!b.army){battleResult(w,f,true,100,0);return "";}
        if(paid)c.money-=12;
        bool won=int(roll(w,100))<min(98,f.odds+paid*12);
        // A lone sentry cannot inflict a fixed percentage of casualties on a
        // much larger column in a successful automated breakthrough.
        int survival=won?40+f.odds/2+paid*8:10+f.odds/3+paid*10;
        if(won&&f.attack>2*f.defense){
            int loss=(50*f.defense+f.attack/2)/f.attack;
            survival=max(survival,100-loss*(paid?2:3)/3);
        }
        battleResult(w,f,won,survival,won?100:15+f.odds/2+paid*8);
        return "";
    }
    if(usesCivicOrder(request))--w.ap;
    switch(a){
    case Research:c.research=i;break;
    case Government:c.govt=i;break;
    case Workforce:t.jobs=j;break;
    case Belief:c.faith=i;break;
    case Taxes:c.tax=i;break;
    case Survey:
        c.money-=8;
        for(int k=0;k<w.endIndex();++k)if(w.inside(k)&&w.distance(i,k)<=3)w.tiles[k].seen|=mask(w,s)|(1<<(s+8));
        sight(w);break;
    case DeclareWar:hostilities(w,s,i);break;
    case DeclineOffer:{
        auto& p=w.links[s][i];auto& q=w.links[i][s];
        bool decline=q.offer!=0;
        p.offer=q.offer=0;
        notify(w,i,string(nations[s])+(decline?" declined your proposal.":" withdrew their proposal."));
        notify(w,s,decline?"Offer declined.":"Proposal withdrawn.");
        break;
    }
    case OpenBorders:case Trade:case Peace:case Aid:case Sanction:case Spy:case Sabotage:{
        auto& p=w.links[s][i];auto& q=w.links[i][s];
        if(a==Trade||a==Peace||a==OpenBorders){
            int treaty=a==Trade?1:a==Peace?2:3;
            string agreement=a==Trade?"Trade route":a==Peace?"Peace pact":"Trade + open borders";
            if(w.human(i)&&q.offer!=treaty){
                bool counter=q.offer!=0;
                p.offer=treaty;q.offer=0;
                notify(w,i,string(nations[s])+(counter?" counters with ":" proposes ")+agreement+". Press D to respond.");
                notify(w,s,string(counter?"Counteroffer":"Proposal")+" sent to "+nations[i]+".");
                break;
            }
            const bool accepted=q.offer==treaty;
            p.offer=q.offer=0;
            if(a!=Peace){
                p.trade=q.trade=10;
                if(a==OpenBorders)p.open=q.open=10;
                // Trade charts the partner's port, never its garrison. An ally
                // who has not encountered that partner gets no coordinates.
                const int theirs=capital(w,i),ours=capital(w,s);
                for(int viewer=0;viewer<w.players;++viewer){
                    if(w.ally(viewer,s)&&w.met(viewer,i))w.tiles[theirs].seen|=1<<viewer;
                    if(w.ally(viewer,i)&&w.met(viewer,s))w.tiles[ours].seen|=1<<viewer;
                }
            }else{
                p.peace=q.peace=8;
                p.brokered=!accepted;q.brokered=accepted;
                if(p.war)news(w,s,string(nations[s])+" and "+nations[i]+" ended their war.",i);
                p.war=q.war=false;p.warStart=q.warStart=0;
            }
            p.opinion=q.opinion=min(50,p.opinion+4);
            notify(w,s,agreement+" with "+nations[i]+".");notify(w,i,agreement+" with "+nations[s]+".");
        }else if(a==Aid){
            c.money-=35;w.civ[i].money+=35;p.opinion=q.opinion=min(50,p.opinion+12);
            if(!w.ally(s,i))c.favor+=2;
            notify(w,i,string(nations[s])+" sent 35 credits.");
        }else if(a==Sanction){
            p.open=q.open=p.trade=q.trade=p.offer=q.offer=0;p.embargo=q.embargo=6;
            provoke(w,i,a);
            notify(w,i,string(nations[s])+" imposed a six-round embargo.");
        }else if(a==Spy){
            c.money-=45;p.intel=4;c.studied+=min(80,2*income(w,i).science);
            notify(w,s,"Stole research. "+string(nations[i])+" pursues "+wins[w.civ[i].focus]+".");
            sight(w);
        }else{
            c.money-=55;auto& victim=w.tiles[capital(w,i)];
            victim.damage=3;victim.works/=2;provoke(w,i,a);
            notify(w,i,"Sabotage at "+cityName(victim)+". Repair or wait 3 rounds.");
        }
        break;
    }
    case Build:
        if(t.project!=j){
            if(t.project==Colony)c.ore+=40;
            if(j==Colony)c.ore-=40;
            t.project=j;t.works=0;
        }
        break;
    case Rush:
        c.money-=price(w,t);
        if(c.mobilized)trainForWar(w,t,workCost(w,activeProject(w,t)));
        else complete(w,t);
        break;
    case Special:tactical(w,i,j,kind);break;
    case SendFood:
        t.food-=5;b.food+=5;notify(w,s,cityName(t)+" sent 5 food to "+cityName(b)+".");break;
    case Assist:{
        ++t.builds[builder(t,1,false)];
        int add=min(3,workCost(w,b.project)-b.works);
        b.works+=add;
        notify(w,s,cityName(b)+"  /  "+projects[b.project].name+" +"+to_string(add)+" work.");
        if(b.works>=workCost(w,b.project))complete(w,b);
        break;
    }
    case Pave:{
        auto path=marchPath(w,i,j,moveRange(w,i,Worker),true);
        int charge=roadPrice(w,path);
        for(int h:path)buildRoad(w.tiles[h]);
        c.money-=charge;
        notify(w,s,"Road linked. "+to_string(charge/8)+" new sections for "+to_string(charge)+" credits.");
        moveCivilian(t,b,Worker,charge/8,s);sight(w);break;
    }
    case MoveWorker:case MoveSettler:
        moveCivilian(t,b,a==MoveWorker?Worker:Settler,0,s);sight(w);break;
    case Improve:{
        ++t.builds[builder(t,1,false)];
        int site=kind<0?i:kind;
        auto& field=w.tiles[site];c.money-=8;
        if(field.district<0)field.district=closestCity(w,site,s);
        if(j==Road)buildRoad(field);
        else{field.paved=field.road();field.improvement=j;}
        string effect=j==Quarry&&field.resource==DuneGold?"+2 ore and +3 credits while gold lasts":benefits[j];
        notify(w,s,string(workNames[j])+" finished. "+effect+".");break;
    }
    case BuyLand:case InfluenceLand:
        if(a==BuyLand)c.money-=12;else c.culture-=10;
        t.owner=s;t.camp=-1;t.influence=0;t.pressure=-1;t.cultural=a==InfluenceLand;
        t.district=closestCity(w,i,s);
        t.disaster=min(t.disaster,disasterLimit(w,i));
        notify(w,s,"Hex "+to_string(w.hexNumber(i))+(a==BuyLand?" purchased for 12 credits.":" joined through cultural influence.")+(t.district>=0?"  /  "+cityName(w.tiles[t.district]):""));
        sight(w);break;
    case AdvanceLine:
        c.money-=12;transfer(w,t,b,kind,request);b.owner=s;b.district=closestCity(w,j,s);
        b.disaster=min(b.disaster,disasterLimit(w,j));sight(w);break;
    case Settle:{
        --t.settlers;t.moved[Settler]=min(t.settlers,t.moved[Settler]);
        t.held[Settler]=min(t.held[Settler],deployable(t,Settler));
        t.autoWorkers=allWorkersAuto(w,s);
        t.district=-1;t.pop=1;t.loyalty=72;t.improvement=NoWork;t.paved=false;
        t=foundingCrew(c,t);
        t.name=s;
        for(auto& q:w.tiles)if(&q!=&t&&q.pop&&q.name%4==s)t.name=max(t.name,q.name+4);
        for(int k:w.nearTiles(i)){
            auto& n=w.tiles[k];
            if(!w.inside(k))continue;
            if(n.openLand()||(n.owner<0&&n.terrain==6)){n.owner=s;n.district=i;}
            else if(n.owner==s&&n.terrain==6)n.district=i;
        }
        notify(w,s,cityName(t)+" founded with "+to_string(t.workers)+" workers and "+to_string(t.army)+" troops. Press F for city works.");
        sight(w);break;
    }
    case March:
        transfer(w,t,b,kind,request);
        if(b.owner<0)b.camp=s;
        sight(w);break;
    case Rally:
        for(int k:w.nearTiles(i))if(w.tiles[k].side()==s)transfer(w,w.tiles[k],t,-1,MarchReserve);
        sight(w);break;
    case Muster:t.ready=Infantry;c.money-=24;c.ore-=3;deployMilitary(t,Infantry,recruit(w,s));sight(w);break;
    case Festival:c.money-=16;t.loyalty=min(100,t.loyalty+25);break;
    case Repair:c.money-=12;t.damage=0;break;
    case Convert:
        c.culture-=10;provoke(w,b.owner,a);
        if(b.pressure!=s){b.influence=0;b.pressure=s;}
        b.influence+=25+(c.govt==2)*10+(c.faith!=w.civ[b.owner].faith)*5;
        notify(w,b.owner,string(nations[s])+" is influencing your border.");
        if(b.influence>=50+(b.pop?b.loyalty:0)){
            // The new administration can commission only one legal garrison.
            int released=max(0,b.army-armyLimit(w,s));
            if(released)retain(b,b.army-released);
            take(w,j,s);b.cultural=true;
            notify(w,s,"The border voted to join you."+ (released?" "+to_string(released)+" excess soldiers stood down.":""));
        }
        break;
    default:break;
    }
    victory(w,s);return "";
}
Gathering gather(World& w,int destination,const std::vector<int>& candidates,int kind,bool commit){
    Gathering result;
    const int s=w.active;
    if(!w.inside(destination)||w.tiles[destination].side()!=s)return result;
    auto& stack=result.stack;
    stack=w.tiles[destination];
    if(kind< -1||kind>=Worker||w.winner>=0||stack.terrain==6)return result;

    // Resolve ties by tile ID so the same area always produces the same
    // formation, regardless of drag direction or repeated pointer samples.
    std::array<bool,N> seen{};
    std::vector<std::pair<int,int>> nearby;
    for(int i:candidates){
        if(!w.inside(i)||i==destination||seen[i])continue;
        seen[i]=true;
        const auto& t=w.tiles[i];
        if(t.side()!=s||t.terrain==6||!deployable(t,kind))continue;
        nearby.emplace_back(w.distance(i,destination),i);
    }
    std::sort(nearby.begin(),nearby.end());
    // Every eligibility check sees the same borders and sight as the preview.
    std::vector<Tile> departures;
    int experience=stack.army*stack.veteran;
    for(auto entry:nearby){
        int i=entry.second;
        if(stack.army>=armyLimit(w,s)||!check(w,March,i,destination,kind).empty()){
            ++result.skipped;
            continue;
        }
        Tile from=w.tiles[i];
        transfer(w,from,stack,kind,March);
        int n=w.tiles[i].army-from.army;
        experience+=n*w.tiles[i].veteran;
        result.sources.push_back(i);
        result.moved+=n;
        if(from.owner==s&&!from.army)++result.exposed;
        if(commit)departures.push_back(from);
    }
    if(result.moved){
        // Round once across all contributors, including the original garrison.
        stack.veteran=(experience+stack.army/2)/stack.army;
        trimTraits(stack);
        if(commit){
            for(std::size_t k=0;k<departures.size();++k)w.tiles[result.sources[k]]=departures[k];
            w.tiles[destination]=stack;
            sight(w);
            victory(w,s);
        }
    }
    return result;
}
#include "exploration.inl"

static bool contact(const World& w,int at){
    for(int i:w.nearTiles(at)){
        const auto& t=w.tiles[i];
        if(visible(w,w.active,i)&&t.army&&!w.ally(w.active,t.side()))return true;
    }
    return false;
}
static Exploration exploreStep(World& w,int i){
    auto& t=w.tiles[i];
    const int mask=t.exploring;
    Ranks moving{};
    for(int k=0;k<Worker;++k)if(mask&(1<<k)){
        // Wait for the full group. A manual move this turn cannot be used twice.
        if(t.moved[k])return {-1,"Auto explore scheduled for next turn."};
        moving[k]=troops(t,k);
    }
    auto stop=[&](const char* why){
        t.exploring=0;
        return Exploration{-1,"Exploration stopped on hex "+to_string(w.hexNumber(i))+". "+why};
    };
    if(count(moving)>armyLimit(w,w.active))return stop("Split this reserve first.");
    if(contact(w,i))return stop("Rival troops nearby.");
    const int range=moveRange(w,i,count(moving)==moving[Scout]?Scout:Infantry);
    const int end=exploreDestination(w,i,range,moving[Scout]?3:1);
    if(end<0)return stop("No safe route to unseen land.");
    auto& dest=w.tiles[end];
    transferRanks(t,dest,moving);
    if(dest.owner<0)dest.camp=w.active;
    sight(w);
    if(contact(w,end))return {end,"Exploration stopped on hex "+to_string(w.hexNumber(end))+". Rival troops nearby."};
    dest.exploring=mask;
    return {end,"Exploring from hex "+to_string(w.hexNumber(end))+". X stops. K fortifies."};
}
Exploration toggleExplore(World& w,int i,int kind){
    if(w.winner>=0||!w.inside(i)||!w.human(w.active)||w.tiles[i].side()!=w.active)
        return {-1,"Select your own formation."};
    auto& t=w.tiles[i];
    int mask=militaryMask(t,kind);
    if(!mask)return {-1,"Select scouts or other troops to explore."};
    if((t.exploring&mask)==mask){
        t.exploring&=~mask;
        return {-1,"Auto explore off. Remaining moves are yours."};
    }
    t.exploring|=mask;
    auto result=exploreStep(w,i);
    if(result.destination>=0||t.exploring){
        t.fortified&=~mask;
        for(int k=0;k<Worker;++k)if(mask&(1<<k))t.held[k]=0;
    }
    return result;
}
static void runExplorers(World& w){
    for(int i=0;i<w.endIndex();++i){
        const auto& t=w.tiles[i];
        if(t.side()!=w.active||!t.exploring)continue;
        auto result=exploreStep(w,i);
        int at=result.destination<0?i:result.destination;
        if(!w.tiles[at].exploring)notify(w,w.active,result.message);
    }
}
static void turn(World& w,int s){
    // Lock the previewed batch before research, growth or a siege timer changes.
    if(w.civ[s].mobilized)for(auto& t:w.tiles)
        if(t.owner==s&&t.pop&&!t.damage&&!t.warProject)t.warProject=activeProject(w,t);
    auto& c=w.civ[s];auto net=income(w,s);
    const bool inFlight=c.stage==3;
    c.money=max(0,c.money+net.money);c.ore+=net.ore;c.culture+=net.culture;
    c.favor+=advocates(w,s);
    if(c.research>=0){
        c.studied+=net.science;
        if(c.studied>=scienceCost(w,c.research)){
            int k=c.research;c.studied-=scienceCost(w,k);c.tech|=1<<k;
            c.era=max(c.era,k>=Fusion?5:k>=Computing?4:k>=Electricity?3:k>=Steel?2:1);
            notify(w,s,string("Discovered ")+techs[k].name+".");
            removeTech(c,0);
        }
    }
    for(int i=0;i<w.endIndex();++i){
        auto& t=w.tiles[i];if(t.side()!=s)continue;
        if(!c.money&&net.money<0&&t.army>1)retain(t,t.army-1);
        if(t.owner!=s)continue;
        t.ready=-1;
        if(!t.disaster&&(t.resource==2||t.resource==4||t.resource==DuneGold)){
            ++t.mined;
            if(t.mined==37)notify(w,s,string(resourceNames[t.resource])+" on hex "+to_string(w.hexNumber(i))+" runs out in five turns.");
            if(t.mined>=42){
                notify(w,s,string(resourceNames[t.resource])+" depleted on hex "+to_string(w.hexNumber(i))+".");
                t.resource=0;
            }
        }
        if(!t.pop)continue;
        // Governors only assign idle domestic projects. They never rush,
        // replace orders, use the treasury or start a space project.
        if(!c.mobilized&&t.governor&&!t.damage&&!t.project&&!t.pending.front()){
            auto choose=[&](int id){
                if(!t.project&&check(w,Build,i,id).empty())t.project=id;
            };
            if(t.pop>=capacity(t)-1||t.loyalty<40)choose(House);
            if(t.pop>=capacity(t)-1||localOutput(w,i).food<=0)choose(Farm);
            if(t.army<=2)choose(Fort);
            if(t.disaster){choose(WeatherNet);choose(Shelter);}
            for(int id:{Mill,School,Barracks,Garrison,WarCollege,Factory,Grid,Market,Bank,Shelter,Harbor,WeatherNet,Temple,House,Farm,Fort})choose(id);
            for(auto& branch:buildingLines)for(int id:branch)choose(id);
        }
    }
    // Freeze transfers once, after governor orders and before any city grows,
    // finishes production or revolts. No re-export of another city's aid.
    const auto plan=roadPlan(w,s);
    for(int i=0;i<w.endIndex();++i){
        auto& t=w.tiles[i];
        if(t.owner!=s||!t.pop)continue;
        // A breach grants one complete response turn. Repair a layer only
        // when the defender has gone a whole interval without losing one.
        if(t.wallHit)t.wallHit=false;
        else if(t.wallLoss){
            --t.wallLoss;
            notify(w,s,cityName(t)+" repaired a wall layer.");
        }
        auto y=localOutput(w,i);
        y.food+=plan[i].food;y.work+=plan[i].work;
        t.food+=y.food;
        if(t.food>=growth(t)){
            if(t.pop<capacity(t)){t.food-=growth(t);++t.pop;}
            else t.food=growth(t);
        }
        if(t.food<0){t.pop=max(1,t.pop-1);t.food=0;t.loyalty-=8;}
        int delta=3-2*c.tax+t.has(House)+t.has(Fort)+2*t.has(Citadel)+t.has(Garrison)+t.has(Cathedral)-2*(t.pop>=capacity(t))-3*(t.disaster>0)-2*(c.govt==3);
        if(t.damage){--t.damage;delta-=3;}
        else if(c.mobilized)trainForWar(w,t,y.work);
        else if(t.project){
            // A finished batch waiting for space has already used its work.
            // Once the city can receive it, let the next project start now.
            if(deploymentReady(w,i)&&!deploymentShortfall(w,i))complete(w,t);
            if(t.project){
                t.works+=y.work;
                if(t.works>=workCost(w,t.project))complete(w,t);
            }
        }
        t.loyalty=clamp(t.loyalty+delta,0,100);
        if(t.loyalty<25&&delta<0)notify(w,s,cityName(t)+" risks revolt. Hold a festival.");
        if(!t.loyalty){
            if(towns(w,s)>1){
                notify(w,s,cityName(t)+" broke away.");take(w,i,-1);
            }else{
                t.loyalty=30;retain(t,max(1,t.army/2));c.money/=2;notify(w,s,"Capital unrest halved troops and credits.");
            }
        }
    }
    for(auto& t:w.tiles)t.seen&=~(1<<(8+s));
    settleOutcomes(w,s,net,inFlight);
    sight(w);victory(w,s);
}
static void season(World& w){
    for(int i=0;i<w.players;++i)for(int j=0;j<w.players;++j){
        auto& p=w.links[i][j];
        if(p.war&&w.round==p.warStart+truceDelay)notify(w,i,"Peace talks open with "+string(nations[j])+". Press D to negotiate.");
        if(p.war&&w.round==p.warStart+warFatigue&&!w.human(j))notify(w,i,string(nations[j])+" will accept a truce. Press D to end the war.");
        if(p.trade){--p.trade;p.opinion=min(50,p.opinion+1);}
        if(p.open&&!--p.open)notify(w,i,"Borders closed with "+string(nations[j])+". Press D to renew trade and passage.");
        if(p.peace&&!--p.peace)p.brokered=false;
        if(p.intel)--p.intel;
        if(p.embargo)--p.embargo;
        if(p.opinion<0)++p.opinion;
    }
    for(auto& t:w.tiles)if(t.disaster)--t.disaster;
    if(w.round%6==0){
        std::vector<int> cities;
        for(int i=0;i<w.endIndex();++i)if(w.tiles[i].pop>0&&w.tiles[i].owner>=0)cities.push_back(i);
        if(!cities.empty()){
            int where=cities[roll(w,unsigned(cities.size()))];
            auto& t=w.tiles[where];
            if(w.round%18==0){
                w.civ[t.owner].money+=38;notify(w,t.owner,"A trade fair in "+cityName(t)+" earned 38 credits.");
            }else{
                for(int i=0;i<w.endIndex();++i)if(w.inside(i)&&w.distance(where,i)<=2)w.tiles[i].disaster=disasterLimit(w,i);
                string reason=t.terrain==5?"Blizzard":t.terrain==4?"Storm":"Drought";
                if(w.round>=36&&t.terrain==0&&!t.has(Farm)&&!t.has(Shelter)){
                    t.terrain=w.climate==2?5:3;
                    notify(w,t.owner,cityName(t)+" lost its grassland. Terraces protect soil in future storms.");
                }
                notify(w,t.owner,reason+" near "+cityName(t)+(t.disaster==0?
                    ". Weather network protected the district.":t.disaster==1?
                    ". Shelter reduced disruption to 1 round.":" for 3 rounds. Build a disaster shelter to limit losses."));
            }
        }
    }
    sight(w);
}
void advance(World& w){
    if(w.winner>=0)return;
    if(w.human(w.active)){runWorkers(w);runExplorers(w);}
    // Clear before economic losses, rebellions and rotation to the next seat.
    for(auto& t:w.tiles)if(t.side()==w.active){t.moved={};t.movedGrads={};t.held={};t.builds={};}
    for(auto& t:w.tiles){
        if(t.ship==w.active)t.sailed=false;
        if(t.owner==w.active)t.fightersUsed=t.bombersUsed=0;
        t.surveyed=0;t.jammed=false;t.trail=false;t.supplied=false;
    }
    turn(w,w.active);
    for(auto& t:w.tiles)if(t.owner==w.active&&t.raid>0)--t.raid;
    if(w.winner>=0)return;
    for(int k=0;k<w.players;++k){
        w.active=(w.active+1)%w.players;
        if(w.active==w.first){
            if(w.round>=w.roundLimit){
                w.winner=w.players;w.ending=Draw;
                return;
            }
            ++w.round;season(w);
        }
        if(towns(w,w.active))break;
    }
    for(auto& t:w.tiles){
        if(t.side()==w.active){
            t.guard=t.reactions=t.radarBoost=0;t.planesUsed={};
            if(t.reload)--t.reload;
        }
        if((t.ship>=0?t.ship:t.side())==w.active){
            t.aaSpent=t.intercepted=false;t.usedDeckFighters=t.usedDeckTorpedoes=0;
        }
    }
    w.ap=actionCount(w,w.active);
}
} // namespace empire
