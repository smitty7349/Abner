#pragma once
#include "game.h"
#include <filesystem>
#include <fstream>
#include <stdexcept>

namespace theater {
using namespace riven;
namespace fs=std::filesystem;

struct Mission {
    int seed=1,terrain=0,attack=10,defense=10,tech=0;
    static Mission read(const fs::path& dir){
        if(!dir.is_absolute()||fs::exists(dir/"outcome.txt"))
            throw std::runtime_error("Choose a fresh battle from Empires.");
        std::ifstream file(dir/"mission.txt");
        Mission m;int format;string extra;
        if(!(file>>format>>m.seed>>m.terrain>>m.attack>>m.defense>>m.tech)||format!=1||(file>>extra)||
           m.seed<=0||m.terrain<0||m.terrain>5||m.attack<1||m.attack>999||
           m.defense<1||m.defense>999||m.tech<0||m.tech>5)
            throw std::runtime_error("The battle orders are invalid. Return to Empires and try again.");
        return m;
    }
    MapId map()const{
        constexpr MapId terrainMap[]={MapId::Malachite,MapId::Serpent,MapId::Switchback,
                                      MapId::Copper,MapId::Sound,MapId::Divide};
        return terrainMap[terrain];
    }
};

// The player has already paid for these troops on the empire map. Both
// forces arrive in waves. Only the deployed portion can take casualties.
struct Sortie {
    Game g;
    Mission mission;
    V center{},home[2]{},post[3]{};
    static constexpr int limit=240*ticksPerSecond,spacing=45*ticksPerSecond,waves=5;
    int arrived=0,score[2]{};
    vector<Kind> roster[2][waves];
    int cost[2]{},fielded[2]{};
    bool won()const{return g.winner==0;}
    bool done()const{return g.winner>=0;}
    V ground(V p)const{return g.nav.snap(p,Land,0);}
    explicit Sortie(Mission m):mission(m){
        auto& nav=g.nav;
        nav.load(m.map(),1+(m.seed-1)%999999);
        g.stationary=true;
        // Retain the simulation's armor, visibility, navigation and HQ rules.
        // Field tactics replace the base-building AI for both armies.
        g.reset(MatchMode::Siege,{5,0,0,0,100,5});
        g.configureDuel(3);
        g.seams.clear();
        center=V{nav.middle.x,nav.H-32.f};
        home[0]=ground(center-V{51,0});home[1]=ground(center+V{51,0});
        g.beacons.clear();
        for(int i=0;i<3;++i){
            post[i]=ground(center+V{(i-1)*14.f,(i-1)*19.f});
            g.beacons.push_back({post[i]});
        }
        for(int side:{0,1}){
            auto* hq=g.find(side,HQ);
            hq->p=home[side];hq->shore=nav.coast(hq->p);hq->wet=false;
            int dir=side?-1:1;
            g.add(side,Depot,ground(home[side]+V{0,7}));
            g.add(side,Flak,ground(home[side]+V{dir*5.f,-5}));
            int own=side?m.defense:m.attack,opposing=side?m.attack:m.defense;
            int bonus=clamp(int(roundf(5.f*(own-opposing)/(own+opposing))),-2,3);
            for(int wave=0;wave<waves;++wave){
                auto& r=roster[side][wave];
                r={Tank,Raider};
                if(wave%2==0)r.push_back(Truck);
                if(wave==0)r.insert(r.end(),{Raider,Tank,Arty,Gunship});
                if(wave==1)r.push_back(Tank);
                if(wave==2)r.push_back(Gunship);
                if(wave==3)r.push_back(Arty);
                if(wave==4)r.push_back(Vanguard);
                if(bonus<=-1&&wave%2==0)r.erase(r.begin()+1);
                if(bonus<=-2&&wave%2==1)r.erase(r.begin()+1);
                if(bonus>=1&&wave%2==0)r.push_back(Tank);
                if(bonus>=2&&wave%2==1)r.push_back(Raider);
                if(bonus>=3&&wave==0)r.push_back(Vanguard);
                if(!side&&m.tech>=2&&wave==1)r.push_back(ShieldPack);
                if(!side&&m.tech>=4&&wave==3)r.push_back(Vanguard);
                for(Kind k:r)cost[side]+=int(spec[k].cost);
            }
        }
        deploy();
        g.resetTerrain();g.economy();g.scan();
    }
    void deploy(){
        for(int s:{0,1}){
            int i=0;
            for(Kind k:roster[s][arrived]){
                V p=home[s]+V{(s?-1.f:1.f)*(9+(i/4)*3),(s?-1.f:1.f)*((i%4)-1.5f)*3.4f};
                auto& e=g.add(s,k,ground(p));e.face=s?pi/2:-pi/2;
                if(!s&&arrived<mission.tech&&k==Tank){
                    e.tier=2;e.hp=e.type().hp;
                }
                fielded[s]+=int(spec[k].cost);++i;
            }
        }
        ++arrived;
    }
    static V formation(int slot){
        return unit(slot*2.39996f)*(1.45f*sqrtf(float(slot%18)));
    }
    // Use only public post ownership and identified contacts to redirect
    // mobile columns. Keep artillery at standoff range on the friendly side.
    void direct(int s){
        float pressure[3]{};
        for(auto& e:g.all)if(e.up()&&e.side!=s&&g.seen(e,s)==2)
            for(int i=0;i<3;++i)if(dist(e.p,post[i])<16)pressure[i]+=captureWeight(e.k);
        int slots[3]{};
        for(auto& e:g.all)if(e.side==s&&e.up()&&e.mobile()){
            float best=-1e6f;int target=0;
            for(int i=0;i<3;++i){
                float value=(g.beacons[i].owner==s?0.f:1.f)+min(3.f,.7f*pressure[i])-
                    slots[i]*1.23f-dist(e.p,post[i])*.047f;
                if(value>best){target=i;best=value;}
            }
            V dest=post[target]+formation(slots[target]++);
            bool siege=e.k==Arty;
            if(siege)dest.x+=s?15.f:-15.f;
            if(dist(e.p,dest)>6)g.command(e,ground(dest),false,0,false,siege?-1:target);
        }
    }
    void step(bool autoplay=false){
        if(done())return;
        if(arrived<waves&&g.ticks>=spacing*arrived)deploy();
        if(g.ticks%(ticksPerSecond*5)==0){
            direct(1);
            if(autoplay)direct(0);
        }
        g.step();
        for(auto& b:g.beacons)if(b.scoring())++score[b.owner];
        if(done()){
            if(g.winner>1)g.finish(1,"Both HQs fell. The defender holds.");
        }else if(g.ticks>=limit){
            g.finish(score[0]>score[1]?0:1,score[0]==score[1]?"Scores tied. The defender holds.":"Time expired");
        }
    }
    int remaining(int s)const{
        float alive=float(cost[s]-fielded[s]);
        for(auto& e:g.all)if(e.side==s&&e.mobile())
            alive+=spec[e.k].cost*clamp(e.hp/e.type().hp,0.f,1.f);
        // Campaign logistics hold 35% of the army behind the front.
        // The remaining 65% arrive in five waves over three minutes.
        return 35+clamp(int(roundf(65*alive/cost[s])),0,65);
    }
    void commit(const fs::path& dir)const{
        if(!done())throw std::runtime_error("The encounter is still active.");
        auto tmp=dir/"outcome.tmp";
        std::ofstream out(tmp);
        out<<"1 "<<int(won())<<" "<<remaining(0)<<" "<<100-remaining(1)<<"\n";
        out.close();
        if(!out)throw std::runtime_error("Cannot record the battle result.");
        fs::rename(tmp,dir/"outcome.txt");
    }
};
}
