#include "game.h"

namespace riven {
// The defense line uses existing staffed land factories. Its small batches
// are independent of the vehicle queue and share the same metal balance.
string Game::fabricate(Entity& site,int recipe){
    if(site.experimental||site.k!=Factory||!site.up()||site.reboot||winner>=0)return "Choose a working land factory.";
    if(recipe==2)return enqueue(site,Truck);
    if(recipe<0||recipe>1)return "Choose a kit type.";
    if(site.fabrication.size()>=8)return "Defense queue full.";
    site.fabrication.push_back(recipe);
    return {};
}
void Game::workShop(Entity& site){
    if(site.fabrication.empty()||site.k!=Factory||!site.up()||site.reboot)return;
    int type=site.fabrication.front();
    auto& kits=stocks[site.side];
    int& count=type?kits.stasis:kits.pulse;
    int cost=type?105:90;
    if(team[site.side].metal<cost||count>pulseLimit-3)return;
    site.fabricating+=dt*trainingRate(site);
    if(site.fabricating+.0001f<8)return;
    team[site.side].metal-=cost;
    count+=3;
    site.fabrication.pop_front();site.fabricating=0;
}
int Game::placeField(Entity& worker,V center,int count,bool stasis){
    int placed=0;
    // Snap batches to a small common grid. Keep partial batches and skip
    // blocked cells without discarding earlier engineer tasks.
    for(int i=0;i<9&&placed<count;++i){
        V at=center;
        if(i)at+=unit((i-1)*pi*.25f)*6;
        if(!placePulse(worker,at,true,true).empty())continue;
        worker.orders.back().stasis=stasis;
        ++placed;
    }
    return placed;
}
int Game::housed(const Entity& depot)const{
    int n=0;
    for(auto& u:all)if(u.hp>0&&u.carrier==depot.id)++n;
    return n;
}
int Game::shelter(Entity& depot,bool release){
    if(depot.k!=Depot||depot.wet||(!release&&!depot.up()))return 0;
    int n=0,room=2+2*depot.level()-housed(depot);
    for(auto& u:all)if(!release&&room>0&&u.side==depot.side&&trainedUnit(u.k)&&
            !u.partner&&!flagship(u.k)&&u.type().domain==Land&&
            dist(u.p,depot.p)<=depot.serviceRadius()&&idle(u)){
        u.carrier=depot.id;u.p=depot.p;u.finishedTick=-1;--room;++n;
    }else if(release&&u.carrier==depot.id&&u.hp>0){
        u.carrier=0;
        u.p=nav.snapLand(depot.p+unit(n*2.39996f)*5,depot.p);
        ++n;
    }
    return n;
}
}
