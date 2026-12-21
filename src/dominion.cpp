#include "dominion.h"
#include "game.h"
#include <istream>
#include <ostream>

namespace riven {
static bool provinceId(int id){return id>=0&&id<mapCount;}

Dominion::Dominion(int world):planet(world){
    owner.fill(-1);
    owner[int(MapId::Delta)]=1;
    owner[int(MapId::Crown)]=2;
    owner[stronghold]=3;
}
int Dominion::neighbor(int id,int dx,int dy){
    if(!provinceId(id)||abs(dx)+abs(dy)!=1)return id;
    int x=id%5+dx,y=id/5-dy;
    return x>=0&&x<5&&y>=0&&y<5?5*y+x:id;
}
bool Dominion::linked(int a,int b){
    return provinceId(a)&&provinceId(b)&&abs(a%5-b%5)+abs(a/5-b/5)==1;
}
const char* Dominion::discovery(int id){
    if(id==relicSites[0])return "Foundry   /   +120 starting metal";
    if(id==relicSites[1])return "Crew   /   Start with an engineer";
    if(id==relicSites[2])return "Grid   /   Start with a reactor";
    return "";
}
int Dominion::owned()const{
    return int(std::count(owner.begin(),owner.end(),0));
}
int Dominion::relics()const{
    int n=0;
    for(int id:relicSites)n+=owner[id]==0;
    return n;
}
int Dominion::bonus()const{
    return 12*max(0,owned()-1)+(owner[relicSites[0]]==0?120:0);
}
int Dominion::rival(int id)const{
    if(!provinceId(id))return 0;
    if(id==threat)return invader;
    if(owner[id]>=0)return owner[id];
    // Independent provinces are contested by an expedition from the nearest
    // rival stronghold, even before their territory reaches its frontier.
    int x=id%5,y=id/5;
    return x>2&&y>2?3:y>x?2:1;
}
bool Dominion::borders(int id,int side)const{
    for(int j=0;j<mapCount;++j)if(owner[j]==side&&linked(j,id))return true;
    return false;
}
bool Dominion::connected(int except)const{
    // A counterattack may cost one province. Never cut off a whole branch.
    std::array<bool,mapCount> seen{};
    std::array<int,mapCount> route{};
    int n=1;
    seen[0]=true;
    for(int i=0;i<n;++i)
        for(int j=1;j<mapCount;++j)
            if(!seen[j]&&j!=except&&!owner[j]&&linked(j,route[i])){
                seen[j]=true;route[n++]=j;
            }
    return n+(except>=0)==owned();
}
bool Dominion::playable(int id)const{
    if(!provinceId(id)||complete())return false;
    if(owner[0]!=0)return id==0;
    if(owner[id]==0)return id==threat;
    // A player who ignores the warning loses the threatened site. Do not
    // let the new acquisition depend on that site for access or relics.
    if(id==stronghold&&(owned()-(threat>=0)<target||relics()!=3||
       (threat>=0&&*discovery(threat))))return false;
    for(int j=0;j<mapCount;++j)
        if(owner[j]==0&&j!=threat&&linked(id,j))return true;
    return false;
}
int Dominion::next()const{
    if(complete()||playable(stronghold))return stronghold;
    if(threat>=0)return threat;
    int best=0,distance=mapCount;
    for(int i=0;i<mapCount;++i)if(playable(i)){
        auto steps=[&](int j){return abs(i%5-j%5)+abs(i/5-j/5);};
        int d=relics()==3?steps(stronghold):mapCount;
        for(int j:relicSites)if(owner[j])d=min(d,steps(j));
        if(d<distance){best=i;distance=d;}
    }
    return best;
}
void Dominion::expand(){
    // Each turn one rival can annex a single neighboring independent map.
    for(int k=0;k<3;++k){
        int side=1+(turns+k-1)%3;
        for(int i=0;i<mapCount;++i){
            int j=(7*turns+i)%mapCount;
            if(j&&owner[j]==-1&&borders(j,side)){
                owner[j]=side;return;
            }
        }
    }
}
void Dominion::threaten(int protectedSite){
    if(turns%4||owned()<4)return;
    for(int i=0;i<mapCount;++i){
        int j=(3*turns+i)%mapCount;
        if(!j||j==protectedSite||owner[j]||!connected(j))continue;
        for(int k=0;k<mapCount;++k)if(owner[k]>0&&linked(j,k)){
            threat=j;invader=owner[k];return;
        }
    }
}
bool Dominion::buyShipment(){
    if(complete()||shipment||credits<aidPrice)return false;
    credits-=aidPrice;shipment=true;return true;
}
bool Dominion::makeTruce(){
    if(threat<0||credits<trucePrice)return false;
    credits-=trucePrice;threat=-1;invader=0;return true;
}
static bool expeditionKind(Kind k){
    return trainedUnit(k)&&!flagship(k);
}
void Dominion::muster(const Game& game,int id){
    // Power goes first so a captured base is useful even to a new commander.
    vector<const Entity*> sites,crew;
    for(auto& e:game.all)if(!e.side&&e.up()){
        if(e.k>HQ&&e.k<=ShieldHub)sites.push_back(&e);
        if(expeditionKind(e.k)&&veteran(e)>0)crew.push_back(&e);
    }
    std::stable_sort(sites.begin(),sites.end(),[](auto* a,auto* b){
        return a->k==Power&&b->k!=Power;
    });
    auto& base=bases[id];base.clear();
    for(auto* e:sites){
        base.push_back({e->k,e->p,e->tier,clamp(int(roundf(100*e->hp/e->type().hp)),1,100)});
        if(int(base.size())==maxSites)break;
    }
    std::stable_sort(crew.begin(),crew.end(),[](auto* a,auto* b){return a->merit>b->merit;});
    for(auto* e:crew){
        veterans.push_back({e->k,e->merit,e->callSign});
        if(int(veterans.size())==maxCrew)break;
    }
}
void Dominion::finish(int id,bool won,const Game* game){
    if(!playable(id))return;
    if(game&&(int(game->nav.id)!=id||game->nav.seed!=seed(id)))return;
    // Settle the expedition on completion. Resuming or abandoning a battle
    // cannot repeatedly spend reserves or pay out a second reward.
    shipment=false;
    veterans.clear();
    ++turns;
    lost=claimed=-1;
    if(threat>=0&&(id!=threat||!won)){
        lost=threat;owner[lost]=invader;bases[lost].clear();
    }
    threat=-1;invader=0;
    if(won){claimed=id;owner[id]=0;}
    if(won&&game)muster(*game,id);
    credits=min(99,credits+(won?2+owned()+((turns-1)%5==2?4:0):1));
    if(!complete()&&owner[0]==0){
        expand();
        threaten(id);
    }
}

MatchMode Dominion::mode(int id)const{
    if(!provinceId(id))return MatchMode::Classic;
    if(battlefields[id].frontier)return MatchMode::Frontier;
    static constexpr MatchMode modes[]={MatchMode::Classic,MatchMode::Hill,MatchMode::Siege,
                                        MatchMode::Flags,MatchMode::Blitz};
    return modes[(id+id/5+planet)%5];
}
MatchRules Dominion::rules(int id)const{
    MatchMode m=mode(id);
    MatchRules r=defaultMatches()[int(m)];
    if(m==MatchMode::Classic)r.minutes=15;
    if(m==MatchMode::Frontier)r.outposts=id==stronghold?20:id>=int(MapId::Crown)?10:5;
    if(planet==1){r.metal=800;r.pace=min(200,r.pace+25);}
    if(planet==2){r.metal=400;if(m==MatchMode::Frontier)r.outposts=20;}
    return r;
}
int Dominion::sides(int id)const{
    return mode(id)==MatchMode::Frontier?(planet==2||id>=int(MapId::Crown)?4:3):2;
}
void Dominion::reinforce(Game& game,int id)const{
    auto clear=[&](V p,float size){
        for(auto& e:game.all)if(e.up()&&dist(e.p,p)<size+e.type().size)return false;
        return true;
    };
    // Revalidate against the current grid, map, gifts and HQ location. A
    // career promotion since the original match may occupy a saved site.
    Entity surveyor{0,0,Engineer,game.nav.home(0),0,1};
    int free=game.team[0].cap-game.team[0].load;
    for(auto site:bases[id]){
        V p=site.p;
        if(drain(site.kind)>free||!game.checkSite(surveyor,site.kind,p).empty())continue;
        bool blocked=false;
        for(auto& e:game.all)if(e.mobile()&&dist(e.p,p)<spec[site.kind].size+e.type().size)blocked=true;
        if(blocked)continue;
        auto& e=game.add(0,site.kind,p);
        e.p=p;e.shore=game.nav.coast(p);e.wet=e.shore<0;
        e.tier=site.tier;e.hp=e.type().hp*site.health*.01f;e.shield=e.shieldLimit();
        game.clearGround(e);
        free+=e.output()-drain(e.k);
    }
    for(auto crew:veterans){
        if(free<drain(crew.kind))continue;
        auto& type=spec[crew.kind];
        V start=type.domain==Sea?game.harbor[0]:game.nav.home(0);
        for(int i=0;i<32;++i){
            float angle=i*pi/8;
            V p=game.nav.snap(start+V{cosf(angle),sinf(angle)}*(i<16?6.f:10.f),type.domain);
            if(!clear(p,type.size))continue;
            auto& e=game.add(0,crew.kind,p);
            e.merit=crew.merit;e.callSign=crew.callSign;game.clearGround(e);free-=drain(crew.kind);break;
        }
    }
}
void Dominion::apply(Game& game,int id)const{
    if(!playable(id)||int(game.nav.id)!=id||game.nav.seed!=seed(id))return;
    auto& career=game.career;
    career.enabled=true;career.province=id;career.rival=rival(id);
    career.planet=planet;
    game.team[0].metal+=bonus()+(shipment?180:0);
    if(intercept())game.team[1].metal+=150;
    if(aid())game.team[0].crystals=min(resourceCap,game.team[0].crystals+3);
    V base=game.nav.home(0);
    // Keep the expedition crew clear of the separate career rank grants.
    if(owner[relicSites[1]]==0)game.clearGround(game.add(0,Engineer,base+V{-4,-3}));
    if(owner[relicSites[2]]==0){
        auto* hq=game.find(0,HQ);
        for(V offset:{V{-6,10},V{0,12},V{-8,-6},V{10,4},V{0,-10}}){
            V p=base+offset;
            if(hq&&game.checkSite(*hq,Power,p).empty()&&
               std::none_of(game.all.begin(),game.all.end(),[&](const Entity& e){
                   return e.side==0&&e.mobile()&&dist(e.p,p)<4;
               })){
                auto& power=game.add(0,Power,p);
                game.clearGround(power);break;
            }
        }
    }
    game.economy();reinforce(game,id);game.economy();game.scan();
}
void Dominion::write(std::ostream& out)const{
    // Keep the earlier record layout for a pristine home campaign. This
    // allows unmodified profiles to round-trip before adopting a new world.
    bool pristine=!planet&&!turns&&!shipment&&!credits&&veterans.empty()&&
        std::all_of(bases.begin(),bases.end(),[](auto& b){return b.empty();});
    bool ranked=std::any_of(veterans.begin(),veterans.end(),[](auto& e){return e.kind>=Vanguard||e.merit>9||e.callSign;});
    out<<(pristine?"D1 ":ranked?"D3 ":"D2 ")<<turns<<' '<<threat<<' '<<invader<<' '<<claimed<<' '<<lost;
    for(int side:owner)out<<' '<<side;
    if(pristine){out<<'\n';return;}
    out<<'\n'<<planet<<' '<<credits<<' '<<int(shipment)<<' '<<veterans.size();
    for(auto& e:veterans){out<<' '<<int(e.kind)<<' '<<e.merit;if(ranked)out<<' '<<e.callSign;}
    for(auto& base:bases){
        out<<' '<<base.size();
        for(auto& s:base)out<<' '<<int(s.kind)<<' '<<int(roundf(s.p.x*1024))<<' '
            <<int(roundf(s.p.z*1024))<<' '<<s.tier<<' '<<s.health;
    }
    out<<'\n';
}
bool Dominion::read(std::istream& in){
    Dominion d;
    string tag;
    if(!(in>>tag>>d.turns>>d.threat>>d.invader>>d.claimed>>d.lost)||(tag!="D1"&&tag!="D2"&&tag!="D3")||
        d.turns<0||d.turns>1000000)return false;
    for(int& side:d.owner)if(!(in>>side)||side<-1||side>3)return false;
    int held=d.owned();
    if(held>d.turns||d.owner[0]>0||(held?d.owner[0]!=0||!d.connected():d.owner!=Dominion{}.owner))return false;
    if(d.complete()?(held<=target||d.relics()!=3||d.claimed!=stronghold||d.threat!=-1):
       d.owner[stronghold]!=3)return false;
    if(d.threat==-1){
        if(d.invader)return false;
    }else if(!provinceId(d.threat)||!d.threat||d.owner[d.threat]||d.invader<1||d.invader>3||
             d.turns%4||held<4||!d.borders(d.threat,d.invader)||!d.connected(d.threat))return false;
    if(d.claimed!=-1&&(!provinceId(d.claimed)||d.owner[d.claimed]||d.claimed==d.threat))return false;
    if(d.lost!=-1&&(!provinceId(d.lost)||d.owner[d.lost]<1||!held))return false;
    if(tag=="D2"||tag=="D3"){
        int count,k;
        if(!(in>>d.planet>>d.credits>>d.shipment>>count)||d.planet<0||d.planet>=planetCount||
           d.credits<0||d.credits>99||count<0||count>maxCrew||(count&&d.claimed<0))return false;
        for(int i=0;i<count;++i){
            int n;
            if(!(in>>k>>n)||k<0||k>=MeshCount||!expeditionKind(Kind(k))||n<3||n>(tag=="D3"?18:9))return false;
            int sign=0;
            if(tag=="D3"&&(!(in>>sign)||sign<0||sign>100000000))return false;
            d.veterans.push_back({Kind(k),n,sign});
        }
        for(int i=0;i<mapCount;++i){
            if(!(in>>count)||count<0||count>maxSites||(count&&d.owner[i]))return false;
            int extent=battlefields[i].width*1024;
            for(int j=0;j<count;++j){
                int x,z,t,h;
                if(!(in>>k>>x>>z>>t>>h)||k<=HQ||k>ShieldHub||x<=0||x>=extent||z<=0||z>=extent*5/8||
                   t<1||t>3||h<1||h>100)return false;
                d.bases[i].push_back({Kind(k),{x/1024.f,z/1024.f},t,h});
            }
        }
    }
    *this=std::move(d);
    return true;
}
}
