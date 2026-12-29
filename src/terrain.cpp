#include "game.h"

namespace riven {
void Game::resetTerrain(){
    // Keep the original Riven Sound prop stream after the terrain mesh's 186624 samples.
    unsigned layout=nav.id<MapId::Serpent?147:147+int(nav.id);
    std::mt19937 gen(layout+uint32_t(nav.seed)*0x9e3779b9u);
    gen.discard(186624);
    auto rnd=[&](){return gen()/4294967296.f;};
    scenery.clear();cover.assign(nav.N,{});unseenClearings.clear();pickups.clear();
    // Equal salvage for all starts, including the unused fourth corner.
    bool frontier=nav.frontier(),desert=nav.biome()==3;
    int copies=frontier?4:nav.seed?2:1;
    float clusters=(frontier?78.f:348.f/copies)*nav.scale*nav.scale;
    for(int cluster=0;cluster<clusters;++cluster){
        V origin{rnd()*nav.W,rnd()*nav.H};
        if(frontier)origin={origin.x*.5f,nav.middle.z+origin.z*.5f};
        if(copies==2)origin.x*=.5f;
        float edge=min(min(origin.x,nav.W-origin.x),min(origin.z,nav.H-origin.z));
        bool ridge=edge<5||cluster%9==0;
        if(desert&&nav.tiles[nav.cell(origin)]==Surface::Ridge)ridge=true;
        for(int j=0;j<(ridge?26:14);++j){
            V a=origin+unit(rnd()*6.28f)*rnd()*6;
            if(frontier&&(a.x>=nav.middle.x||a.z<=nav.middle.z||sq(a-nav.home(0))<16*16))continue;
            if(copies==2&&a.x>=nav.middle.x)continue;
            float d=nav.coast(a);
            if(d<-.8f)continue;
            if((nav.seed||nav.id!=MapId::Sound)&&nav.tiles[nav.cell(a)]==Surface::Road)continue;
            bool clear=false;
            for(auto& b:beacons)if(dist(a,b.p)<(frontier?14.f:6.f))clear=true;
            for(auto& e:all)if(dist(a,e.p)<e.type().size+2.5f)clear=true;
            for(auto p:seams)if(dist(a,p)<3)clear=true;
            if(clear)continue;
            Kind k=d<1.2f||ridge?Rock:(rnd()<.65f?Fir:Scrub);
            if(desert&&k==Fir&&d>8)k=rnd()<.48f?Rock:Scrub;
            if(nav.biome()==4&&!ridge&&d>-.24f&&d<3.4f)k=Scrub;
            float size=k==Rock?(ridge?.72f+rnd()*2.1f:.19f+rnd()*.58f):(.4f+rnd()*.78f);
            if(d<1.2f)size*=.52f;
            if(a.x>0&&a.x<nav.W&&a.z>0&&a.z<nav.H){
                float yaw=rnd()*6;
                for(int side=0;side<copies;++side)
                    scenery.push_back({k,nav.mirror(a,side),size,yaw+side*pi*.5f});
            }
        }
    }
    for(auto& o:scenery){
        auto& tile=cover[nav.cell(o.p)];
        if(o.k==Fir)++tile.trees;
        if(o.k==Rock)++tile.rocks;
    }
    for(const auto& e:all)clearGround(e);
}

// Use the same cells as salvage. A preview must not expose a distant rival's path.
bool Game::shelter(V p,Kind prop,bool preview)const{
    if(int(cover.size())!=nav.N)return false;
    int count=0;
    for(int z=max(0,int(p.z)-4);z<=min(nav.H-1,int(p.z)+4);++z)
        for(int x=max(0,int(p.x)-4);x<=min(nav.W-1,int(p.x)+4);++x){
            int i=z*nav.W+x;
            const auto& tile=cover[i];
            if(preview?tile.cleared:tile.spent)continue;
            int n=prop==Fir?tile.trees:tile.rocks;
            if(n&&sq(nav.pos(i)-p)<=16){
                count+=n;
                if(count>=2)return true;
            }
        }
    return false;
}
void Game::clearGround(const Entity& e){
    if(!e.active()||e.plane()||e.type().domain==Sea)return;
    V radius=e.mobile()?V{e.type().size,e.type().size}:footprint(e.k);
    int x0=max(0,int(e.p.x-radius.x-1)),x1=min(nav.W-1,int(e.p.x+radius.x+1));
    int z0=max(0,int(e.p.z-radius.z-1)),z1=min(nav.H-1,int(e.p.z+radius.z+1));
    auto& t=team[e.side];
    int before=t.recovered(),rockBatches=t.rocks/salvageBatch,treeBatches=t.trees/salvageBatch;
    bool seen=!e.side||e.sight==2;
    for(int z=z0;z<=z1;++z)for(int x=x0;x<=x1;++x){
        int index=z*nav.W+x;
        auto& tile=cover[index];
        if(seen)tile.cleared=true;
        if(tile.spent)continue;
        tile.spent=true;
        if(!seen&&(tile.trees||tile.rocks))unseenClearings.push_back(index);
        // Sites and idle spawns are cleared for visibility. Only travel earns salvage.
        if(e.mobile()&&e.moving){
            t.trees+=tile.trees;t.rocks+=tile.rocks;
        }
    }
    int amount=t.recovered()-before;
    if(!amount)return;
    t.metal+=float(amount);
    int crystal=t.crystals,bio=t.biomass;
    if(career.enabled){
        // Progress is shared by all units on this side, including partial batches.
        t.crystals=min(resourceCap,crystal+t.rocks/salvageBatch-rockBatches);
        t.biomass=min(resourceCap,bio+t.trees/salvageBatch-treeBatches);
    }
    if(e.side)return;
    // Combine nearby finds so a forest crossing reads as one rising amount.
    for(auto& pickup:pickups)if(pickup.until>time+.7f&&sq(pickup.p-e.p)<36){
        pickup.crystals+=t.crystals-crystal;pickup.biomass+=t.biomass-bio;
        pickup.amount+=amount;pickup.p=e.p;pickup.until=time+1.5f;return;
    }
    pickups.push_back({e.p,amount,time+1.5f,t.crystals-crystal,t.biomass-bio});
}
void Game::revealGround(){
    // A distant opponent cannot be tracked from disappearing trees on the map.
    unseenClearings.erase(std::remove_if(unseenClearings.begin(),unseenClearings.end(),[&](int i){
        auto& tile=cover[i];
        if(tile.cleared)return true;
        if(reconCovers(0,nav.pos(i))){tile.cleared=true;return true;}
        for(auto& e:all)if(!e.side&&e.up()&&sq(e.p-nav.pos(i))<225){
            tile.cleared=true;return true;
        }
        return false;
    }),unseenClearings.end());
}
}
