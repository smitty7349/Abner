#include "game.h"

namespace riven {
namespace {
// Test an entire mirrored group before announcing any of it. A crowded
// approach cannot give one commander more offers than another.
bool openSite(const Game& g,V p,int side,bool sea,float gap){
    const auto& nav=g.nav;
    int cell=nav.cell(p);
    if(sea?nav.depth[cell]>-2.f:nav.depth[cell]<2.f)return false;
    if(!sea&&nav.regions[Land][cell]!=nav.regions[Land][nav.cell(nav.home(side))])return false;
    for(int i=0;i<g.players;++i)if(dist(p,nav.home(i))<max(24.f,nav.W*.14f))return false;
    if(g.mode==MatchMode::Flags)for(auto& flag:g.flags)if(dist(p,flag.home)<14)return false;
    for(auto& b:g.beacons)if(dist(p,b.p)<gap)return false;
    for(auto ore:g.seams)if(sq(p-ore)<49)return false;
    for(auto& drop:g.space.drops.pods)if(dist(p,drop.p)<gap)return false;
    for(auto& e:g.all)if(e.active()&&!e.plane()&&dist(p,e.p)<e.type().size+7)return false;
    return true;
}

void landWave(Game& g,int wave){
    auto& pods=g.space.drops.pods;
    pods.clear();
    const auto& nav=g.nav;
    std::mt19937 stream(uint32_t(nav.seed)+65537u*uint32_t(nav.id)+0x9e3779b9u*uint32_t(wave+1));
    constexpr Kind rotation[]={Tank,Boat,Truck,Raider};
    for(Kind cargo:{MeshCount,rotation[wave%4]}){
        // Favor open approaches. If a late-game base has grown into the
        // landing area, widen the search before skipping the whole group.
        for(int attempt=0;attempt<2048;++attempt){
            float gap=attempt<1024?max(16.f,.05f*nav.W):16.f;
            V origin=nav.pos(nav.cell({8.f+float(stream()%(nav.W/2-16)),
                                        nav.middle.z+8.f+float(stream()%(nav.H/2-16))}));
            if(attempt<1024&&dist(origin,nav.home(0))>.35f*nav.W)continue;
            bool clear=true;
            for(int s=0;s<g.players&&clear;++s)
                clear=openSite(g,nav.mirror(origin,s),s,cargo==Boat,gap);
            if(!clear)continue;
            for(int s=0;s<g.players;++s)pods.push_back({nav.mirror(origin,s),cargo});
            break;
        }
    }
}

bool deploy(Game& g,int side,const SupplyPod& pod){
    Kind k=pod.cargo;
    if(k==MeshCount||g.team[side].freePower()<drain(k))return false;
    // Keep the gift next to the claimant even if a structure has since
    // been built over the pod. Never snap across a strait or into a wall.
    auto domain=spec[k].domain;
    const auto& region=g.nav.regions[domain];
    for(int i=0;i<=12;++i){
        V p=i<12?pod.p+unit(i*pi/6)*3.f:pod.p;
        int cell=g.nav.cell(p);
        if(!g.nav.ok(cell,domain)||region[cell]!=region[g.nav.cell(pod.p)])continue;
        bool occupied=false;
        for(auto& e:g.all)if(e.active()&&!e.plane()){
            V half=e.mobile()?V{e.type().size,e.type().size}:footprint(e.k);
            if(fabsf(p.x-e.p.x)<half.x+spec[k].size&&fabsf(p.z-e.p.z)<half.z+spec[k].size){
                occupied=true;break;
            }
        }
        if(occupied)continue;
        g.add(side,k,p);
        ++g.team[side].units;
        g.team[side].load+=drain(k);
        return true;
    }
    return false;
}
}

void SupplyDrops::step(Game& g){
    if(!enabled||g.practice||g.winner>=0||g.ticks<first)return;
    if((g.ticks-first)%interval==0){
        landWave(g,(g.ticks-first)/interval);
        if(!pods.empty()){
            eventTick=g.ticks;
            message="Supply pods landed!   Ctrl+O then 9 to locate   /   Send a surface unit";
        }
    }
    for(auto& pod:pods){
        if(pod.claimed)continue;
        int side=-1;
        pod.contested=false;
        for(auto& e:g.all){
            if(!e.up()||e.reboot||!captureWeight(e.k,e.fixed)||sq(e.p-pod.p)>radius*radius)continue;
            if(side>=0&&side!=e.side){pod.contested=true;break;}
            side=e.side;
        }
        if(side<0||pod.contested)continue;
        pod.claimed=true;
        bool recruited=deploy(g,side,pod);
        if(!recruited)g.team[side].metal+=metal;
        if(side==0){
            eventTick=g.ticks;
            if(recruited)message=string("Reinforcement recovered    /    ")+spec[pod.cargo].name;
            else{
                g.pickups.push_back({pod.p,metal,g.time+1.5f});
                message=pod.cargo==MeshCount?"Supply pod    /    ":"No power or landing space    /    ";
                message+="+"+std::to_string(metal)+" metal";
            }
        }
    }
}

// Divert one nearby scout at most, after ordinary AI decisions. Leave
// builders, escorts, flag carriers and defenders at their assigned jobs.
void SupplyDrops::scout(Game& g,int side)const{
    if(pods.empty()||g.difficulty==Difficulty::Easy||g.team[side].units<4)return;
    Entity* runner=nullptr;
    V target{};
    float best=g.difficulty==Difficulty::Hard?70.f:45.f;
    for(auto& e:g.all){
        if(e.side!=side||!e.up()||e.reboot||e.partner||e.wave||e.cd>0||e.orders.size()>1||
           (e.k!=Raider&&e.k!=Boat&&e.k!=Truck))continue;
        if(!e.orders.empty()&&(e.orders.front().focus||e.boarding()||e.orders.front().patrol))continue;
        if(g.mode==MatchMode::Flags&&(g.flags[side].dropped||g.flags[side].carrier||g.flags[!side].carrier==e.id))continue;
        for(auto& pod:pods){
            if(pod.claimed||pod.contested)continue;
            float cost=dist(e.p,pod.p);
            if(!e.orders.empty()&&sq(e.orders.front().p-pod.p)<radius*radius)return;
            if(cost<best&&g.access(e.k,e.p,pod.p)==Access::Direct){
                best=cost;runner=&e;target=pod.p;
            }
        }
    }
    if(runner)g.command(*runner,target);
}
}
