#pragma once
#include "templates.h"

static void checkAutoSites(){
    using namespace riven;
    Game g;g.bots[1]=false;
    V home=g.nav.home(0);
    auto& worker=g.add(0,Engineer,home+V{6,0});
    auto preview=[&](Kind kind,int count,V center,bool wide){
        auto sites=autoSites(g,worker,kind,count,center,wide);
        assert(int(sites.size())<=count);
        float previous=-1;
        for(size_t i=0;i<sites.size();++i){
            V p=sites[i].p;
            assert(sites[i].k==kind&&g.checkSite(worker,kind,p).empty()&&sq(p-sites[i].p)==0);
            assert(previous<=sq(p-center)&&sq(p-center)<=autoSiteRadius*autoSiteRadius);
            previous=sq(p-center);
            V gap=footprint(kind)*2;
            if(wide&&kind!=Mine)gap+=V{8,8};
            for(size_t j=0;j<i;++j){
                V d=p-sites[j].p;
                assert(fabsf(d.x)>=gap.x||fabsf(d.z)>=gap.z);
            }
        }
        return sites;
    };

    g.team[0].metal=0;
    for(int n:{4,20,50}){
        auto grid=preview(Power,n,home,false);
        assert(int(grid.size())==n&&g.stamp(worker,grid,false).empty());
    }
    assert(preview(Power,4,home,true).size()==4);
    for(int k=Power;k<=ShieldHub;++k){
        auto grid=preview(Kind(k),3,k==Yard?g.harbor[0]:home+V{.35f,-.2f},false);
        assert(grid.size()==3&&g.stamp(worker,grid,false).empty());
    }
    assert(worker.orders.empty()&&g.team[0].metal==0);
    auto reserved=preview(Power,4,home,false);
    for(auto& s:reserved)assert(!overlaps(s,{HQ,home}));
    assert(g.stamp(worker,reserved,true).empty());
    auto next=preview(Power,4,home,false);
    assert(next.size()==4&&g.stamp(worker,next,false).empty());
    for(auto a:reserved)for(auto b:next)assert(!overlaps(a,b));
    worker.orders.clear();

    // Riven Sound has two nearby land deposits and one offshore deposit.
    auto ore=preview(Mine,maxLayout,home,false);
    auto wide=preview(Mine,maxLayout,home,true);
    assert(ore.size()==3&&wide.size()==ore.size());
    for(size_t i=0;i<ore.size();++i)
        assert(sq(ore[i].p-g.seams[i])==0&&sq(ore[i].p-wide[i].p)==0);
    g.add(0,Mine,ore[0].p);
    worker.orders.push_back({ore[1].p,0,false,-1,true,Mine});
    auto remaining=preview(Mine,10,home,false);
    assert(remaining.size()==1&&sq(remaining[0].p-ore[2].p)==0);
    assert(autoSites(g,worker,Power,0,home,false).empty());
    assert(autoSites(g,worker,Power,maxLayout+1,home,false).empty());
    assert(autoSites(g,worker,HQ,1,home,false).empty());
    assert(autoSites(g,worker,Power,1,{-1,40},false).empty());
    // The player may opt into a map-wide order. Automated openings still stay local.
    auto full=freeDeposits(g,worker,home,500);
    assert(full.size()>remaining.size()&&sq(full.front().p-ore[2].p)==0);
    assert(std::any_of(full.begin(),full.end(),[&](auto& s){return dist(s.p,home)>autoSiteRadius;}));
    assert(freeDeposits(g,worker,home,0).empty());
    assert(g.stamp(worker,full,true,true).empty());
    assert(freeDeposits(g,worker,home,500).empty());
    {
        Game big;
        big.stationary=true;big.nav.load(MapId::Starfall,0,true);
        big.lineup(6);big.reset(MatchMode::Frontier,defaultMatches()[int(MatchMode::Frontier)]);
        auto& engineer=big.add(0,Engineer,big.nav.home(0));
        big.team[0].metal=0;
        auto sites=freeDeposits(big,engineer,engineer.p,int(big.seams.size()));
        assert(sites.size()==160&&big.stamp(engineer,sites,true,true).empty());
        assert(engineer.orders.size()==160&&big.team[0].metal==0);
        assert(freeDeposits(big,engineer,engineer.p,160).empty());
    }
    Game contested;contested.bots[1]=false;
    auto& claimant=contested.add(0,Engineer,{72,100});
    V seam=contested.seams.front();
    auto& rival=contested.add(1,Engineer,seam);
    assert(contested.stamp(claimant,{{Mine,seam}},true,true).empty());
    assert(contested.place(rival,Mine,seam,true).empty());
    claimant.orders.clear();
    auto& rig=contested.all.back();
    rig.sight=0;
    assert(contested.stamp(claimant,{{Mine,seam}},true,true).empty());
    claimant.p=seam;
    float bank=contested.team[0].metal;
    contested.walk(claimant);
    assert(claimant.orders.empty()&&contested.blockedSites==1&&contested.team[0].metal==bank);
    assert(!contested.find(0,Mine,false));
    rig.sight=2;
    assert(!contested.stamp(claimant,{{Mine,seam}},true,true).empty());
    std::cout<<"Automatic land, coastal and deposit placement, spacing and reservations passed\n";
}
