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
    {"Exchange","+5 credits, +2 per route",44,Banking},
    {"Academy","+6 science, +1 per rare deposit",36,Writing},
    {"Ramparts","+9 defense, +1 loyalty",34,-1},
    {"Sanctuary","+5 culture, enables conversion",38,Philosophy},
    {"Residences","+5 housing, +1 loyalty",30,Irrigation},
    {"Port","+6 credits and +2 food on coast",46,Sailing},
    {"Power grid","+5 work, +3 science",66,Electricity},
    {"Infantry","Affordable foot soldiers. Hold the line.",20,-1},
    {"Orbital station","First space step, +8 science",146,Rocketry},
    {"Lunar base","Second space step, +5 ore",204,Fusion},
    {"Colony ship","Reach a new star and win",360,Fusion},
    {"Scouts","Fast riders. Reveal 3 hexes. Hunt rangers and guns.",16,-1},
    {"Rangers","Counter infantry. Strong in forests and hills.",20,-1},
    {"Tanks","Break open ground. Vulnerable to guns.",34,Engines},
    {"Artillery","Crush cities and tanks. Keep a defensive escort.",30,Steel},
    {"Workers","Improve land. Captured if the garrison falls.",15,-1}
};
const Item techs[TechCount]={
    {"Irrigation","Residences and +1 food per city",32,-1},
    {"Metallurgy","Foundries and +1 ore per turn",35,-1},
    {"Writing","Academies, beliefs and scouting",42,-1},
    {"Navigation","Ports, remote coastal marches",68,Irrigation},
    {"Steel","Artillery and stronger infantry",98,Tools},
    {"Philosophy","Councils, sanctuaries and pacts",110,Writing},
    {"Banking","Exchanges and richer trade",130,Writing},
    {"Electricity","Power grids and +1 order",230,Steel},
    {"Engines","Tanks and longer marches",230,Steel},
    {"Computing","Espionage and +3 science per city",360,Electricity},
    {"Rocketry","Build the orbital station",470,Engines},
    {"Fusion","Unlock the lunar base and colony",650,Computing},
    {"Stellar physics","Discovery victory with 4 academies",1600,Fusion}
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
static void news(World& w,const string& message){
    for(int s=0;s<w.players;++s)notify(w,s,message);
}
string cityName(const Tile& t){
    static const char* names[]={"Brinefall","Bellwood","Cinder","Solis","Seaward","Orchard","Ashgate","Vesper",
        "Tern Bay","Laurel","Forge","Halo","Islewatch","Elm","Obsidian","Iris","Reef","Mossbank","Cobalt","Aster",
        "Sailrock","Fern","Copper","Aurora","Lowtide","Alder","Kestrel","Zora","Haven","Thorn","Spire","Altair"};
    return string(names[t.name%32])+(t.name>=32?" "+to_string(t.name/32+1):"");
}
int distance(int a,int b){
    int dz=a/Cols-b/Cols,dx=a%Cols-b%Cols-a/Cols/2+b/Cols/2;
    return (abs(dx)+abs(dz)+abs(dx+dz))/2;
}
std::vector<int> nearTiles(int i){
    std::vector<int> r;r.reserve(6);
    for(int y=max(i/Cols-1,0);y<=min(Rows-1,i/Cols+1);++y)
        for(int x=max(i%Cols-1,0);x<=min(Cols-1,i%Cols+1);++x)
            if(distance(i,y*Cols+x)==1)r.push_back(y*Cols+x);
    return r;
}
static int mask(const World& w,int s){return w.teams?3<<(s&~1):1<<s;}
static void sight(World& w){
    for(auto& t:w.tiles)t.seen&=0xf0f;
    for(int i=0;i<N;++i){
        const auto& t=w.tiles[i];
        if(t.side()<0)continue;
        int bits=mask(w,t.side()),radius=(t.pop||troops(t,Scout))?3:1;
        for(int y=max(0,i/Cols-radius);y<=min(w.rows-1,i/Cols+radius);++y)
            for(int x=max(0,i%Cols-radius);x<=min(w.cols-1,i%Cols+radius);++x){
                int j=y*Cols+x;if(distance(i,j)<=radius)w.tiles[j].seen|=bits*17;
            }
    }
    for(auto& t:w.tiles)if(t.side()>=0)for(int s=0;s<w.players;++s)
        if(w.links[s][t.side()].intel)t.seen|=mask(w,s);
}
bool visible(const World& w,int s,int i){
    if(!w.inside(i))return false;
    if(s<0)return true;
    auto& t=w.tiles[i];
    return (t.seen&(0x110<<s))||(t.side()>=0&&w.links[s][t.side()].intel>0);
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
    for(int i=0;i<N;++i)if(w.tiles[i].owner==s&&w.tiles[i].pop&&(best<0||w.tiles[i].pop>w.tiles[best].pop))best=i;
    return best;
}
static bool coast(const World& w,int i){
    if(w.tiles[i].terrain==4)return true;
    for(int n:nearTiles(i))if(w.tiles[n].terrain==6)return true;
    return false;
}
int capacity(const Tile& t){return 5+2*t.has(Farm)+5*t.has(House);}
int growth(const Tile& t){return 9+4*t.pop;}
int actionCount(const World& w,int s){return 4+(towns(w,s)>=3)+w.civ[s].knows(Electricity);}
int recruit(const World& w,int s){auto& c=w.civ[s];return 4+2*c.knows(Steel)+(c.govt==3)+(s==2);}
int troops(const Tile& t,int kind){
    if(kind==Worker)return t.workers;
    if(kind==Infantry){
        int count=t.army;for(int n:t.specialists)count-=n;return count;
    }
    return kind>=Scout&&kind<=Gun?t.specialists[kind-1]:0;
}
int batch(const World& w,int s,int kind){
    constexpr int numbers[]={0,3,3,2,2,1};
    return kind==Infantry?recruit(w,s):numbers[kind];
}
int trainedKind(int p){
    for(int k=0;k<Units;++k)if(training[k]==p)return k;
    return -1;
}
static bool room(const World& w,const Tile& t,int k){
    return k==Worker?t.workers<6:t.army+batch(w,t.owner,k)<=99;
}
int deployable(const Tile& t,int k){
    if(k==Worker)return t.workers>0;
    return k<0?t.army:troops(t,k);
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
    auto r=lineup(t);
    if(reserveOrder(a))for(auto& v:r)if(v){--v;break;}
    return portion(r,n);
}
int moveRange(const World& w,int i,int kind,Action a){
    int reach=w.civ[w.active].knows(Engines)?7:4;
    if(kind>=0)return reach+(kind==Scout?3:0);
    // A reserve or single-unit order can send only scouts from a mixed stack.
    const auto sent=column(w.tiles[i],kind,a);
    if(sent[Scout]&&sent[Scout]==count(sent))reach+=3;
    return reach;
}
static void applyRanks(Tile& t,const Ranks& r,int direction=1){
    t.army+=direction*count(r);
    for(int k=Scout;k<=Gun;++k)t.specialists[k-1]+=direction*r[k];
}
static void retain(Tile& t,int n){
    auto r=portion(lineup(t),n);
    t.army=0;t.specialists={};applyRanks(t,r);
}
static void transfer(Tile& from,Tile& to,int kind,Action a){
    auto r=column(from,kind,a,99-to.army);
    int n=count(r);if(!n)return;
    int total=to.army+n;
    to.veteran=(to.veteran*to.army+from.veteran*n+total/2)/total;
    applyRanks(to,r);applyRanks(from,r,-1);
    if(!from.army){from.veteran=0;from.camp=-1;}
    if(from.ready>=0&&!troops(from,from.ready))from.ready=-1;
}
int price(const World& w,const Tile& t){return max(0,(workCost(w,t.project)-t.works)*3);}
static int routes(const World& w,int s){
    int n=0;for(int i=0;i<w.players;++i)n+=w.links[s][i].trade>0;return n;
}
Yield output(const World& w,int i){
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
        if(t.road())y.money+=2;
        return y;
    }
    int fields=0,industry=0,rare=0,farms=0,lumber=0;
    for(int j:nearTiles(i)){
        auto& b=w.tiles[j];if(b.owner!=s||b.disaster)continue;
        fields+=(b.terrain==0)+(b.resource==1)*2;
        industry+=b.terrain==1||b.terrain==2;
        rare+=b.resource==4;
        farms+=b.improvement==Crops;lumber+=b.improvement==Sawmill;
    }
    y.food=3+2*farms+(t.terrain==0)+2*(t.resource==1)+min(3,fields)+(s==1)+(c.faith==1)*2+
        c.knows(Irrigation)+(active?3*t.has(Farm)+2*t.has(Harbor):0)-t.pop/2;
    y.work=2+2*lumber+t.pop/2+min(3,industry)+(c.govt==1)*2+(s==2)+(active?4*t.has(Mill)+5*t.has(Grid):0);
    y.money=t.pop*(1+c.tax)/2+1+(s==0)+(c.faith==3)*2+(active?(5+2*routes(w,s))*t.has(Market)+6*t.has(Harbor):0);
    y.science+=2+t.pop/3+(s==3)*2+(c.faith==2)*2+3*c.knows(Computing)+(active?(6+rare)*t.has(School)+3*t.has(Grid):0);
    y.culture+=1+(c.govt==2)*2+(active?5*t.has(Temple):0);
    y.ore+=active&&t.has(Mill);
    // Specialists leave their ordinary work. Larger cities supply more hands.
    int hands=1+t.pop/4;
    switch(t.jobs){
    case 1:y.food+=2*hands;y.work=max(1,y.work-hands);break;
    case 2:y.work+=2*hands;y.food-=hands;break;
    case 3:y.science+=2*hands;y.money-=hands;break;
    case 4:y.culture+=2*hands;y.money-=hands;break;
    }
    if(t.disaster){y.food-=5;y.work=max(1,y.work/2);y.ore=0;}
    if(t.loyalty<35){y.work/=2;y.money/=2;y.science/=2;}
    return y;
}
Yield income(const World& w,int s){
    auto& c=w.civ[s];int upkeep=0;
    Yield y{0,0,4+routes(w,s)*(8+4*c.knows(Banking)),1+int(c.knows(Tools))+5*(c.stage>=2),2+8*(c.stage>=1),0};
    for(int i=0;i<N;++i)if(w.tiles[i].side()==s){
        auto a=output(w,i);const auto& g=w.tiles[i];
        upkeep+=g.army+2*troops(g,Tank)+troops(g,Gun);
        y.food+=a.food;y.work+=a.work;y.money+=a.money;y.ore+=a.ore;y.science+=a.science;y.culture+=a.culture;
    }
    y.money-=upkeep/6;
    return y;
}
void start(World& w,int seed,int climate,int players,int humans,bool teams,int difficulty,int size){
    w=World{};w.layout(clamp(size,0,2));w.rng=w.seed=max(seed,1);w.climate=clamp(climate,0,2);w.teams=teams;
    w.players=teams?4:clamp(players,2,4);w.humans=clamp(humans,1,w.players);w.difficulty=clamp(difficulty,0,2);
    generate(w);
    for(int s=0;s<w.players;++s){
        auto& t=w.tiles[w.home(s)];
        t.owner=s;t.pop=3;t.army=10;t.specialists={2,2,0,0};t.workers=1;t.name=s;t.loyalty=83;
        for(int j:nearTiles(w.home(s)))if(w.tiles[j].terrain!=6&&w.tiles[j].owner<0){
            w.tiles[j].owner=s;w.tiles[j].army=1;
        }
        for(int j=0;j<N;++j)if(w.inside(j)&&distance(w.home(s),j)<=5)w.tiles[j].seen|=mask(w,s);
        w.civ[s].focus=int(roll(w,6));w.civ[s].research=s==2?Tools:s==3?Writing:Irrigation;
        notify(w,s,cityName(t)+" founded. Select a worker or a troop type, then right-click a destination.");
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
    if(!w.inside(i)||!w.inside(j)||distance(i,j)!=1)return false;
    auto& a=w.tiles[i];auto& b=w.tiles[j];
    return (a.road()&&(b.road()||b.pop))||(a.pop&&b.road());
}
// Bucketed shortest paths, in half steps. A hostile tile can end a march,
// never act as a corridor. Workers remain inside the player's borders.
Routes::Routes(const World& w,int start,int range,bool worker,int stop){
    if(!w.inside(start)||w.tiles[start].side()!=w.active||range<=0)return;
    int budget=2*min(range,N);
    std::vector<std::vector<int>> buckets(budget+1);
    previous[start]=start+1;
    buckets[0].push_back(start);
    for(int spent=0;spent<budget;++spent)for(int from:buckets[spent]){
        if(cost[from]!=spent)continue;
        if(from==stop)return;
        const auto& here=w.tiles[from];
        if(!w.ally(w.active,here.side())&&!here.openLand())continue;
        for(int to:nearTiles(from)){
            if(!w.inside(to)||to==start)continue;
            const auto& next=w.tiles[to];
            if(next.owner!=w.active&&(worker||!visible(w,w.active,to)))continue;
            if(next.terrain==6)continue;
            int step=spent+(roadLink(w,from,to)?1:2);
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
    if(!w.inside(a)||!w.inside(b)||distance(a,b)>range*2)return {};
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
    int n=0;for(int i=0;i<w.players;++i)if(!w.ally(i,s)&&w.links[s][i].peace&&w.links[s][i].trade)++n;
    return n;
}
int score(const World& w,int s){
    auto& c=w.civ[s];int points=0;
    for(auto& t:w.tiles){
        if(t.owner==s)points+=8+t.pop*7;
        if(t.side()==s)points+=t.army/3;
    }
    for(int i=0;i<TechCount;++i)points+=c.knows(i)*22;
    return points+c.culture/6+c.money/10+c.stage*95+c.favor*2;
}
int goal(const World& w,int s,int end){
    auto& c=w.civ[s];int labs=0,enemies=0,living=0;
    for(int j=0;j<w.players;++j)if(!w.ally(j,s)){++enemies;living+=towns(w,j)>0;}
    for(auto& t:w.tiles)labs+=t.owner==s&&t.has(School)&&!t.damage;
    switch(end){
    case Domination:return 100-(living*100/max(1,enemies));
    case Wealth:return min(towns(w,s)*100/3,min(100,c.money*100/w.scaled(2100)));
    case Science:return min(100,min(labs*25,c.knows(Stars)?100:c.research==Stars?80+min(19,c.studied/w.scaled(80)):c.era*16));
    case Culture:return min(100,c.culture*100/w.scaled(1300));
    case Council:return min(advocates(w,s)*100/max(1,min(2,living)),min(100,c.favor*100/w.scaled(100)));
    case Space:return c.stage*100/3;
    default:return min(100,w.round*100/Limit);
    }
}
static void victory(World& w,int s){
    if(w.winner>=0||!towns(w,s))return;
    for(int end=0;end<Legacy;++end)if(goal(w,s,end)>=100){w.winner=s;w.ending=end;return;}
}
int queuedProject(const Tile& t,int slot){
    if(!slot)return t.project;
    return slot>0&&slot<=int(t.pending.size())?t.pending[slot-1]:Idle;
}
int queueSize(const Tile& t){
    int n=0;
    while(queuedProject(t,n)!=Idle)++n;
    return n;
}
static string projectRequirements(const World& w,int i,int p){
    const auto& t=w.tiles[i];
    if(p<=Idle||p>=Projects)return "Choose a project";
    if(t.has(p))return "Already built";
    if(p==Harbor&&!coast(w,i))return "Coastal cities only";
    const auto& c=w.civ[t.owner];
    if(p>=Station&&p<=Colony&&c.stage!=p-Station)return "Complete space stages in order";
    return missing(c,projects[p].need);
}
bool validProduction(const World& w){
    // Loading can happen mid-repair or with a full garrison. Check permanent
    // requirements only. Ore for an ordered ship has already been reserved.
    std::array<bool,Players> space{};
    for(int i=0;i<N;++i){
        const auto& t=w.tiles[i];
        bool gap=false;
        int unique=0;
        for(int slot=0;slot<=int(t.pending.size());++slot){
            int p=queuedProject(t,slot);
            if(!p){gap=true;continue;}
            if(gap||!t.pop||t.owner<0||t.owner>=w.players||!projectRequirements(w,i,p).empty())return false;
            if(trainedKind(p)>=0)continue;
            if(unique&(1<<p))return false;
            unique|=1<<p;
            if(p>=Station&&p<=Colony){
                if(space[t.owner])return false;
                space[t.owner]=true;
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
    if(append&&k<0){
        for(int slot=0;slot<queueSize(t);++slot)if(queuedProject(t,slot)==p)return "Already queued";
    }
    if(append&&queueSize(t)>int(t.pending.size()))return "Queue full";
    if(k>=0&&(!append||!t.project)&&!room(w,t,k))return k==Worker?"Six workers here already":"Move troops out first";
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
std::string check(const World& w,Action request,int i,int j,int kind,const Routes* preview){
    Action a=baseOrder(request);
    const int s=w.active;auto& c=w.civ[s];
    if(w.winner!=-1)return "Campaign complete";
    if(i<0||i>=N||j<0||j>=N)return "Choose a target";
    if(a!=Research&&a!=Build&&!w.ap)return "End turn to refresh orders";
    if(a==Research){
        if(i>=TechCount||c.knows(i))return "Already discovered";
        if(i==Stars&&!c.knows(Rocketry))return "Requires Rocketry";
        return missing(c,techs[i].need);
    }
    if(a==Government||a==Belief||a==Taxes){
        int old=a==Taxes?c.tax:a==Belief?c.faith:c.govt;
        if(i>(a==Taxes?2:3)||i==old)return "Current policy";
        return a==Taxes?"":missing(c,a==Government?Philosophy:Writing);
    }
    if(a>=Trade&&a<=Sabotage){
        if(i>=w.players||i==s||!towns(w,i))return "No foreign capital";
        const auto& link=w.links[s][i];
        if(a!=Aid&&w.ally(i,s))return "Permanent ally";
        if(a==Trade||a==Peace){
            if(link.embargo)return "Under embargo";
            if(a==Peace&&!c.knows(Philosophy)&&w.links[i][s].offer!=2)return "Requires Philosophy";
            if(a==Trade?link.trade:link.peace)return "Treaty active";
            if(w.human(i)&&link.offer==(a==Trade?1:2))return "Proposal sent";
            if(!w.human(i)&&link.opinion<(a==Peace?3:-10))return "Send aid to improve relations";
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
        if(t.owner>=0||t.pop||t.terrain==6)return "Select unclaimed land";
        if(t.army&&t.camp!=s)return "Another army holds this ground";
        bool frontier=t.camp==s;
        for(int k:nearTiles(i))if(w.tiles[k].owner==s)frontier=true;
        if(!frontier)return "Choose a border tile or send troops first";
        if(a==BuyLand)return cost(c,12);
        return c.culture>=10?"":"Need 10 culture";
    }
    bool fieldOrder=a==March||a==AdvanceLine||a==Assault||a==Delegate||a==Rally;
    if(t.owner!=s&&!(fieldOrder&&t.camp==s))return "Select your territory first";
    if(a==Improve){
        if(!t.workers)return "Send a worker here";
        if(t.pop||t.terrain==6)return "Choose land outside a city";
        if(t.disaster)return "Wait for the storm to end";
        if(j<Crops||j>Road)return "Choose an improvement";
        if(j==Road&&t.road())return "Road already built";
        if(j!=Road&&t.improvement&&t.improvement!=Road)return "One resource project per tile";
        if(j==Crops&&t.terrain!=0&&t.terrain!=4&&t.resource!=1)return "Needs grass, coast or grain";
        if(j==Quarry&&t.terrain!=2&&t.terrain!=3&&t.resource!=2&&t.resource!=4)return "Needs hills, dunes or ore";
        if(j==Sawmill&&t.terrain!=1)return "Needs forest";
        if(j==Crops||j==Sawmill){
            bool city=false;
            for(int h:nearTiles(i))if(w.tiles[h].owner==s&&w.tiles[h].pop)city=true;
            if(!city)return "Needs an adjacent city";
        }
        return cost(c,8);
    }
    if(a==AdvanceLine||a==March||a==MoveWorker||a==Pave||a==Assault||a==Delegate||a==Convert){
        if(!w.inside(j))return "Outside this world";
        if(i==j||b.terrain==6)return "Choose another land hex";
        if(a==Convert){
            if(!visible(w,s,j))return "Scout the target first";
            if(!t.has(Temple)||t.damage)return "Requires an active sanctuary";
            if(distance(i,j)>3||b.owner<0||w.ally(s,b.owner))return "Rival land within 3 hexes";
            if(b.pop&&towns(w,b.owner)<=1)return "Last city resists conversion";
            if(w.links[s][b.owner].peace)return "Peace pact active";
            return c.culture>=10?"":"Need 10 culture";
        }
        bool worker=a==MoveWorker||a==Pave;
        if(worker){
            if(!t.workers)return "Select a worker";
            if(b.workers>=6)return "Worker limit reached";
        }else{
            if(kind< -1||kind>=Worker)return "Select military units";
            if(!deployable(t,kind))return "No troops selected here";
            if(!sentCount(t,kind,request))return "Release Ctrl to move the last guard";
        }
        if(worker||a==March){
            if(worker&&b.owner!=s)return "Workers need your own land";
            if(a==March&&b.owner!=s){
                if(!visible(w,s,j))return "Scout the target first";
                if(b.camp!=s&&!b.openLand())return "Another nation holds this tile";
            }
            if(a==March&&b.army>=99)return "Destination full";
            if(a!=Pave&&c.knows(Sailing)&&t.has(Harbor)&&b.has(Harbor))return "";
        }else{
            if(!visible(w,s,j))return "Scout the target first";
            if(a==AdvanceLine){
                if(b.owner>=0||b.army||b.pop)return "Territory already occupied";
            }else{
                if(w.ally(s,b.side()))return b.side()==s?"Already yours":"Permanent ally";
                if(b.openLand())return "Choose rival territory";
                if(b.side()>=0&&w.links[s][b.side()].peace)return "Peace pact active for "+to_string(w.links[s][b.side()].peace)+" rounds";
                if(!b.army&&a==Delegate)return "No defenders. Occupy without a general";
            }
        }
        if(a==Pave||distance(i,j)>1){
            int range=moveRange(w,i,worker?Worker:kind,request);
            if(!preview&&distance(i,j)>2*range)return "Out of reach. Move closer or use linked roads";
            std::vector<int> path;
            bool reached=preview?preview->previous[j]!=0:!(path=marchPath(w,i,j,range,worker)).empty();
            if(!reached)return worker?"Use a route through your own land":"No clear route in range. Move closer or scout";
            if(a==Pave){
                if(preview)path=preview->path(j);
                int price=roadPrice(w,path);
                if(!price)return "Route already paved. Release Shift to move";
                for(int k:path)if(w.tiles[k].disaster&&!w.tiles[k].pop&&!w.tiles[k].road())return "Storm on road site";
                return cost(c,price);
            }
        }
        return a==AdvanceLine||a==Delegate?cost(c,12):"";
    }
    if(a==Rally){
        if(t.army>=99)return "Garrison full";
        for(int n:nearTiles(i))if(w.tiles[n].side()==s&&w.tiles[n].army>1)return "";
        return "No adjacent reserves";
    }
    if(a==Settle){
        if(t.pop)return "Already settled";
        for(int n=0;n<N;++n)if(w.tiles[n].pop&&distance(i,n)<3)return "Cities need 3 hexes of separation";
        return cost(c,45,5);
    }
    if(a==Fortify)return t.pop?"Muster at a city":t.army>97?"Garrison full":cost(c,14,2);
    if(!t.pop)return "Select a city";
    if(a==Workforce)return j>4||t.jobs==j?"Current assignment":"";
    if(a==Build)return productionCheck(w,i,j,false);
    if(a==Rush){
        int k=trainedKind(t.project);
        if(k>=0&&!room(w,t,k))return "Make space in this city first";
        return !t.project||t.damage?"No active project":cost(c,price(w,t));
    }
    if(a==Muster)return !room(w,t,Infantry)?"Garrison full":cost(c,24,3);
    if(a==Festival)return t.loyalty>=100?"Loyalty at maximum":cost(c,16);
    if(a==Repair)return t.damage?cost(c,12):"No damage";
    return "Unknown order";
}
// Tenths of a strength point. A counter bonus is capped by targets present,
// so one archer cannot make an entire enemy cavalry stack stronger.
static int power(const Ranks& own,const Ranks& foe,const Tile& field,bool attack){
    bool rough=field.terrain==1||field.terrain==2;
    int foot=own[Infantry]*10;
    int horse=own[Scout]*(attack?9:7)+9*min(own[Scout],foe[Ranger]+foe[Gun]);
    int bows=own[Ranger]*(rough?16:11)+5*min(own[Ranger],foe[Infantry]);
    int tanks=own[Tank]*(rough?21:attack?40:32)+6*min(own[Tank],foe[Ranger]);
    int guns=own[Gun]*(attack?(field.pop?43:16):8)+20*min(own[Gun],foe[Tank]);
    return foot+horse+bows+tanks+guns;
}
static int attackPower(int force,const Nation& c,int rank){
    return max(1,(force*(10+2*c.knows(Steel)+2*c.knows(Engines)+2*(c.govt==3)+rank)+50)/100);
}
// Compare stacks on open ground with no opponent-specific counters.
// Actual odds in the battle council use the destination and its defenders.
int fieldAttack(const World& w,const Tile& t){
    if(!t.army)return 0;
    const Nation independent;
    return attackPower(power(lineup(t),{},Tile{},true),t.side()<0?independent:w.civ[t.side()],t.veteran);
}
Tile reinforcement(const World& w,int from,int to,int kind,Action request){
    Tile departure=w.tiles[from],arrival=w.tiles[to];
    transfer(departure,arrival,kind,request);
    if(arrival.owner<0)arrival.camp=w.active;
    return arrival;
}
Fight forecast(const World& w,int from,int to,int kind,bool reserve,bool one){
    auto& a=w.tiles[from];auto& b=w.tiles[to];auto& c=w.civ[w.active];
    auto attackers=column(a,kind,reserve?AssaultReserve:one?AssaultOne:Assault),defenders=lineup(b);
    int atk=attackPower(power(attackers,defenders,b,true),c,a.veteran);
    if(!b.army)return {from,to,atk,0,100,kind,reserve,one};
    int terrain=b.pop+(b.has(Fort)&&!b.damage?9:0)+(b.terrain==2?3:b.terrain==1?2:0);
    int def=max(1,((power(defenders,attackers,b,false)+terrain*10)*(10+b.veteran+(b.side()>=0&&w.civ[b.side()].knows(Steel)?2:0))+50)/100);
    return {from,to,atk,def,clamp(int(100.*atk*atk/(double(atk)*atk+double(def)*def)),3,97),kind,reserve,one};
}
static void take(World& w,int i,int s){
    auto& t=w.tiles[i];int old=t.owner;t.owner=s;t.camp=-1;t.ready=-1;t.influence=0;t.pressure=-1;t.veteran=0;
    if(t.pop){t.loyalty=43;t.governor=false;t.project=Idle;t.pending={};t.works=0;t.damage=2;}
    if(old>=0&&!towns(w,old)){
        for(auto& b:w.tiles)if(b.side()==old){b.owner=-1;b.camp=-1;b.army=0;b.specialists={};b.workers=0;b.ready=-1;b.veteran=0;}
        for(int j=0;j<w.players;++j)w.links[old][j]=w.links[j][old]={};
        news(w,string(nations[old])+" has lost its last city.");
    }
    sight(w);
}
void battleResult(World& w,Fight f,bool won,int survivors,int damage){
    Action request=f.reserve?AssaultReserve:f.one?AssaultOne:Assault;
    if(!check(w,request,f.from,f.to,f.kind).empty())return;
    auto& a=w.tiles[f.from];auto& b=w.tiles[f.to];
    auto sent=column(a,f.kind,request);
    bool exposed=!b.army;
    if(exposed){won=true;survivors=100;damage=0;}
    int s=w.active,d=b.side(),forces=count(sent);
    int remaining=max(won?1:0,(forces*clamp(survivors,0,100)+(won&&survivors>=90?50:0))/100);
    --w.ap;
    if(d>=0){
        auto& p=w.links[s][d];auto& q=w.links[d][s];
        p.trade=q.trade=p.offer=q.offer=0;p.opinion=q.opinion=max(-50,p.opinion-22);
    }
    string place=b.pop?cityName(b):string(terrainNames[b.terrain])+" "+to_string(f.to+1);
    if(b.pop&&!exposed&&(won||damage>=50)){b.pop=max(1,b.pop-1);b.damage=2;b.loyalty=max(5,b.loyalty-10);}
    applyRanks(a,sent,-1);
    if(won){
        int rank=min(3,a.veteran+!exposed);
        retain(b,0);applyRanks(b,portion(sent,remaining));
        if(!a.army)a.camp=-1;
        take(w,f.to,s);b.veteran=rank;
    }else{
        applyRanks(a,portion(sent,remaining));
        retain(b,max(1,b.army*(100-clamp(damage,0,100))/100));
        b.veteran=min(3,b.veteran+1);
        if(!a.army)a.camp=-1;
        sight(w);
    }
    if(!a.army)a.veteran=0;
    if(a.ready>=0&&!troops(a,a.ready))a.ready=-1;
    if(b.ready>=0&&!troops(b,b.ready))b.ready=-1;
    notify(w,s,exposed?"Occupied "+place+" unopposed.":string(won?"Secured ":"Repelled at ")+place+". "+to_string(forces-remaining)+" troops lost.");
    notify(w,d,exposed?"Unguarded "+place+" fell to "+nations[s]+".":string(won?"Lost ":"Held ")+place+" against "+nations[s]+".");
    victory(w,s);
}
static void complete(World& w,Tile& t){
    int s=t.owner,id=t.project;auto& c=w.civ[s];
    if(!id)return;
    int k=trainedKind(id);
    if(k>=0){
        if(!room(w,t,k)){
            t.works=projects[id].cost;
            notify(w,s,cityName(t)+" training on hold. Move units out.");return;
        }
        int n=batch(w,s,k);
        if(k==Worker)t.workers+=n;
        else{t.army+=n;if(k>Infantry)t.specialists[k-1]+=n;}
        removeProject(t,0);t.ready=k;
        notify(w,s,cityName(t)+" deployed "+to_string(n)+" "+(k==Worker?"worker":unitNames[k])+".");
        return;
    }
    if(id>=Station){
        ++c.stage;
        news(w,string(nations[s])+" completed "+projects[id].name+".");
    }else t.built|=1<<id;
    removeProject(t,0);
    notify(w,s,cityName(t)+" completed "+projects[id].name+".");
}
string act(World& w,Action request,int i,int j,int kind){
    auto error=check(w,request,i,j,kind);if(!error.empty())return error;
    Action a=baseOrder(request);
    int s=w.active;auto& c=w.civ[s];auto& t=w.tiles[i];auto& b=w.tiles[j];
    if(a==Assault||a==Delegate){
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
    if(a!=Research&&a!=Build)--w.ap;
    switch(a){
    case Research:c.research=i;break;
    case Government:c.govt=i;break;
    case Workforce:t.jobs=j;break;
    case Belief:c.faith=i;break;
    case Taxes:c.tax=i;break;
    case Survey:
        c.money-=8;
        for(int k=0;k<N;++k)if(w.inside(k)&&distance(i,k)<=3)w.tiles[k].seen|=mask(w,s)|(1<<(s+8));
        break;
    case Trade:case Peace:case Aid:case Sanction:case Spy:case Sabotage:{
        auto& p=w.links[s][i];auto& q=w.links[i][s];
        if(a==Trade||a==Peace){
            int treaty=a==Trade?1:2;
            if(w.human(i)&&q.offer!=treaty){
                p.offer=treaty;
                notify(w,i,string(nations[s])+" proposes "+(a==Trade?"trade":"peace")+". Accept in Relations.");
                notify(w,s,"Proposal sent to "+string(nations[i])+".");
                break;
            }
            p.offer=q.offer=0;
            if(a==Trade){
                p.trade=q.trade=10;
                // Exchange port locations but keep the partner's army under fog.
                w.tiles[capital(w,i)].seen|=mask(w,s);
                w.tiles[capital(w,s)].seen|=mask(w,i);
            }else p.peace=q.peace=8;
            p.opinion=q.opinion=min(50,p.opinion+4);
            string agreement=a==Trade?"Trade route":"Peace pact";
            notify(w,s,agreement+" with "+nations[i]+".");notify(w,i,agreement+" with "+nations[s]+".");
        }else if(a==Aid){
            c.money-=35;w.civ[i].money+=35;p.opinion=q.opinion=min(50,p.opinion+12);
            if(!w.ally(s,i))c.favor+=2;
            notify(w,i,string(nations[s])+" sent 35 credits.");
        }else if(a==Sanction){
            p.trade=q.trade=p.offer=q.offer=0;p.embargo=q.embargo=6;
            p.opinion=q.opinion=max(-50,p.opinion-12);
            notify(w,i,string(nations[s])+" imposed a six-round embargo.");
        }else if(a==Spy){
            c.money-=45;p.intel=4;c.studied+=min(80,2*income(w,i).science);
            notify(w,s,"Stole research. "+string(nations[i])+" pursues "+wins[w.civ[i].focus]+".");
            sight(w);
        }else{
            c.money-=55;auto& victim=w.tiles[capital(w,i)];
            victim.damage=3;victim.works/=2;p.opinion=q.opinion=max(-50,p.opinion-12);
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
    case Rush:c.money-=price(w,t);complete(w,t);break;
    case Pave:{
        auto path=marchPath(w,i,j,moveRange(w,i,Worker),true);
        int charge=roadPrice(w,path);
        for(int h:path)buildRoad(w.tiles[h]);
        c.money-=charge;
        notify(w,s,"Road linked. "+to_string(charge/8)+" new sections for "+to_string(charge)+" credits.");
        [[fallthrough]];
    }
    case MoveWorker:--t.workers;++b.workers;if(!t.workers&&t.ready==Worker)t.ready=-1;break;
    case Improve:
        c.money-=8;
        if(j==Road)buildRoad(t);
        else{t.paved=t.road();t.improvement=j;}
        notify(w,s,string(workNames[j])+" finished. "+benefits[j]+".");break;
    case BuyLand:case InfluenceLand:
        if(a==BuyLand)c.money-=12;else c.culture-=10;
        t.owner=s;t.camp=-1;t.influence=0;t.pressure=-1;
        notify(w,s,"Hex "+to_string(i+1)+(a==BuyLand?" purchased for 12 credits.":" joined through cultural influence."));
        sight(w);break;
    case AdvanceLine:
        c.money-=12;transfer(t,b,kind,request);b.owner=s;sight(w);break;
    case Settle:{
        c.money-=45;c.ore-=5;t.pop=1;t.loyalty=72;t.improvement=NoWork;t.paved=false;
        t.name=s;
        for(auto& q:w.tiles)if(&q!=&t&&q.pop&&q.name%4==s)t.name=max(t.name,q.name+4);
        for(int k:nearTiles(i)){
            auto& n=w.tiles[k];
            if(n.openLand()){n.owner=s;n.army=1;}
        }
        notify(w,s,cityName(t)+" joined your nation.");sight(w);break;
    }
    case March:
        transfer(t,b,kind,request);
        if(b.owner<0)b.camp=s;
        sight(w);break;
    case Rally:
        for(int k:nearTiles(i))if(w.tiles[k].side()==s)transfer(w.tiles[k],t,-1,MarchReserve);
        sight(w);break;
    case Muster:t.ready=Infantry;c.money-=24;c.ore-=3;t.army=min(99,t.army+recruit(w,s));break;
    case Fortify:c.money-=14;c.ore-=2;t.army+=2;break;
    case Festival:c.money-=16;t.loyalty=min(100,t.loyalty+25);break;
    case Repair:c.money-=12;t.damage=0;break;
    case Convert:
        c.culture-=10;
        if(b.pressure!=s){b.influence=0;b.pressure=s;}
        b.influence+=25+(c.govt==2)*10+(c.faith!=w.civ[b.owner].faith)*5;
        notify(w,b.owner,string(nations[s])+" is influencing your border.");
        if(b.influence>=50+(b.pop?b.loyalty:0)){take(w,j,s);notify(w,s,"The border voted to join you.");}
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
    if(kind< -1||kind>=Worker||w.winner>=0||w.ap<=0||stack.terrain==6)return result;

    // Resolve ties by tile ID so the same area always produces the same
    // formation, regardless of drag direction or repeated pointer samples.
    std::array<bool,N> seen{};
    std::vector<std::pair<int,int>> nearby;
    for(int i:candidates){
        if(!w.inside(i)||i==destination||seen[i])continue;
        seen[i]=true;
        const auto& t=w.tiles[i];
        if(t.side()!=s||t.terrain==6||!deployable(t,kind))continue;
        nearby.emplace_back(distance(i,destination),i);
    }
    std::sort(nearby.begin(),nearby.end());
    // Every eligibility check sees the same borders and sight as the preview.
    std::vector<Tile> departures;
    int experience=stack.army*stack.veteran;
    for(auto entry:nearby){
        int i=entry.second;
        if(stack.army>=99||!check(w,March,i,destination,kind).empty()){
            ++result.skipped;
            continue;
        }
        Tile from=w.tiles[i];
        transfer(from,stack,kind,March);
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
        if(commit){
            for(std::size_t k=0;k<departures.size();++k)w.tiles[result.sources[k]]=departures[k];
            w.tiles[destination]=stack;
            --w.ap;
            sight(w);
            victory(w,s);
        }
    }
    return result;
}
static void turn(World& w,int s){
    auto& c=w.civ[s];auto net=income(w,s);
    c.money=max(0,c.money+net.money);c.ore+=net.ore;c.culture+=net.culture;
    c.favor+=advocates(w,s);
    if(c.research>=0){
        c.studied+=net.science;
        if(c.studied>=scienceCost(w,c.research)){
            int k=c.research;c.studied-=scienceCost(w,k);c.tech|=1<<k;
            c.era=max(c.era,k>=Fusion?5:k>=Computing?4:k>=Electricity?3:k>=Steel?2:1);
            notify(w,s,string("Discovered ")+techs[k].name+".");
            c.research=-1;
            for(int j=0;j<TechCount;++j)if(!c.knows(j)){
                if(meets(c,techs[j].need)&&(j!=Stars||c.knows(Rocketry))){c.research=j;break;}
            }
        }
    }
    for(int i=0;i<N;++i){
        auto& t=w.tiles[i];if(t.side()!=s)continue;
        if(!c.money&&net.money<0&&t.army>1)retain(t,t.army-1);
        if(t.owner!=s)continue;
        t.ready=-1;
        if(!t.disaster&&(t.resource==2||t.resource==4)){
            ++t.mined;
            if(t.mined==37)notify(w,s,string(resourceNames[t.resource])+" on hex "+to_string(i+1)+" runs out in five turns.");
            if(t.mined>=42){
                notify(w,s,string(resourceNames[t.resource])+" depleted on hex "+to_string(i+1)+".");
                t.resource=0;
            }
        }
        if(!t.pop)continue;
        // Governors only assign idle domestic projects. They never rush,
        // replace orders, use the treasury or start a space project.
        if(t.governor&&!t.damage&&!t.project&&!t.pending.front()){
            auto choose=[&](int id){
                if(!t.project&&check(w,Build,i,id).empty())t.project=id;
            };
            if(t.pop>=capacity(t)-1||t.loyalty<40)choose(House);
            if(t.pop>=capacity(t)-1||output(w,i).food<=0)choose(Farm);
            if(t.army<=2)choose(Fort);
            for(int id:{Mill,School,Grid,Market,Harbor,Temple,House,Farm,Fort})choose(id);
        }
        auto y=output(w,i);t.food+=y.food;
        if(t.food>=growth(t)){
            if(t.pop<capacity(t)){t.food-=growth(t);++t.pop;}
            else t.food=growth(t);
        }
        if(t.food<0){t.pop=max(1,t.pop-1);t.food=0;t.loyalty-=8;}
        int delta=3-2*c.tax+t.has(House)+t.has(Fort)-2*(t.pop>=capacity(t))-3*(t.disaster>0)-2*(c.govt==3);
        if(t.damage){--t.damage;delta-=3;}
        else if(t.project){
            t.works+=y.work;
            if(t.works>=workCost(w,t.project))complete(w,t);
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
    sight(w);victory(w,s);
}
static void season(World& w){
    for(int i=0;i<w.players;++i)for(int j=0;j<w.players;++j){
        auto& p=w.links[i][j];
        if(p.trade){--p.trade;p.opinion=min(50,p.opinion+1);}
        if(p.peace)--p.peace;
        if(p.intel)--p.intel;
        if(p.embargo)--p.embargo;
        if(p.opinion<0)++p.opinion;
    }
    for(auto& t:w.tiles)if(t.disaster)--t.disaster;
    if(w.round%6==0){
        std::vector<int> cities;
        for(int i=0;i<N;++i)if(w.tiles[i].pop>0&&w.tiles[i].owner>=0)cities.push_back(i);
        if(!cities.empty()){
            int where=cities[roll(w,unsigned(cities.size()))];
            auto& t=w.tiles[where];
            if(w.round%18==0){
                w.civ[t.owner].money+=38;notify(w,t.owner,"A trade fair in "+cityName(t)+" earned 38 credits.");
            }else{
                for(int i=0;i<N;++i)if(w.inside(i)&&distance(where,i)<=2)w.tiles[i].disaster=3;
                if(w.round>=36&&t.terrain==0&&!t.has(Farm)){
                    t.terrain=w.climate==2?5:3;
                    notify(w,t.owner,cityName(t)+" lost its grassland. Terraces protect soil in future storms.");
                }
                string reason=t.terrain==5?"Blizzard":t.terrain==4?"Storm":"Drought";
                notify(w,t.owner,reason+" near "+cityName(t)+" for 3 rounds. Food and production fall.");
            }
        }
    }
    sight(w);
}
void advance(World& w){
    if(w.winner>=0)return;
    turn(w,w.active);
    if(w.winner>=0)return;
    for(int k=0;k<w.players;++k){
        w.active=(w.active+1)%w.players;
        if(w.active==w.first){
            if(w.round>=Limit){
                int best=-1;
                for(int s=0;s<w.players;++s)if(towns(w,s)){
                    int value=score(w,s)+(w.teams?score(w,s^1):0);
                    if(value>best){w.winner=s;w.ending=Legacy;best=value;}
                }
                return;
            }
            ++w.round;season(w);
        }
        if(towns(w,w.active))break;
    }
    w.ap=actionCount(w,w.active);
}
} // namespace empire
