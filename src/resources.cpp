#include "game.h"

namespace riven {
// Rebuild the same markings from the public ore layout on deployment and
// checkpoint load. Keep the opening seams plain. Colossal's first fifteen
// per start are the local district, followed by the shared ore belts.
void Game::markRareDeposits(){
    rareSeams.clear();
    const int seats=int(seams.size())/seamsPerSide;
    const int first=nav.colossal?15:3;
    const int quota=nav.colossal?(eight?2:4):seamsPerSide<=6?1:2;
    // All mirrors get the same indices, even if fewer players deploy.
    // The inner four starts have a different set of candidate deposits.
    const int mirrors=min(seats,4);
    for(int group=0;group<seats;group+=mirrors){
        vector<int> picked;
        auto point=[&](int seat,int slot){return seams[seat*seamsPerSide+slot];};
        for(int n=0;n<quota;++n){
            int choice=-1;
            float best=-1;
            for(int i=first;i<seamsPerSide;++i){
                if(std::find(picked.begin(),picked.end(),i)!=picked.end())continue;
                bool legal=true;
                for(int j=0;j<mirrors;++j){
                    V p=point(group+j,i);
                    if(!checkFootprint(0,Mine,p,false).empty()){legal=false;break;}
                }
                if(!legal)continue;
                // Prefer the frontiers between bases. Spread subsequent
                // deposits out so a single emplacement cannot own the lot.
                V p=point(group,i);
                float score=sq(p-nav.home(0));
                for(int s=1;s<seats;++s)score=min(score,sq(p-nav.home(s)));
                for(V other:rareSeams)score=min(score,sq(p-other));
                if(score>best){best=score;choice=i;}
            }
            if(choice<0)break;
            picked.push_back(choice);
            for(int j=0;j<mirrors;++j)rareSeams.push_back(point(group+j,choice));
        }
    }
}
bool Game::rareDeposit(V p)const{
    return rareEnabled()&&std::any_of(rareSeams.begin(),rareSeams.end(),[&](V site){
        return sq(site-p)<.01f;
    });
}
bool Game::rareExtractor(const Entity& e)const{
    return e.k==Mine&&e.up()&&!e.reboot&&e.disabledUntil<=ticks&&rareDeposit(e.p);
}
int Game::rareSalvage(int side,const Wreck& wreck)const{
    if(!rareEnabled()||side<0||side>=players||wreck.side==side||wreck.side<0||wreck.side>=players)return 0;
    return min(rareCap-team[side].rareEarths,heavy(wreck.k)?2:1);
}
string Game::researchRare(int side,int index,bool commit){
    if(!rareEnabled()||winner>=0||side<0||side>=players||index<0||index>=int(rareSpecs.size()))
        return "Research unavailable";
    auto& t=team[side];
    if(t.research[index])return "Already researched";
    if(std::none_of(all.begin(),all.end(),[&](const Entity& e){
        return e.side==side&&e.k==Core&&e.up()&&!e.reboot&&e.disabledUntil<=ticks&&e.tier>=index+1;
    }))return "Requires an active tier "+std::to_string(index+1)+" Tech Core";
    int price=rareSpecs[index].cost;
    if(t.rareEarths<price)return "Need "+std::to_string(price-t.rareEarths)+" more Rare Earths";
    if(commit){
        t.rareEarths-=price;
        t.research[index]=true;
        if(index==0)scan();
    }
    return "";
}

// Integer credits keep income deterministic across pause, speed and reload.
// A full stockpile cannot accrue a hidden balance above the cap.
static void accrue(int& stock,int& ticks,int amount,int interval){
    ticks+=amount;
    stock=min(resourceCap,stock+ticks/interval);
    ticks=stock==resourceCap?0:ticks%interval;
}

void updateResources(Game& g){
    if(g.rareEnabled())for(int i=0;i<g.players;++i){
        auto& s=g.team[i];
        // Pool progress so two working mines earn one RE in 22.5 seconds.
        if(s.rareMines&&s.rareEarths<rareCap){
            s.rareTicks+=s.rareMines;
            if(s.rareTicks>=rareInterval){
                s.rareTicks-=rareInterval;
                s.collectRare(1);
            }
        }
    }
    if(!g.career.enabled)return;
    std::array<int,maxSides> sources{};
    std::array<bool,maxSides> training{};
    for(const auto& e:g.all)if(e.up()&&!e.reboot&&e.disabledUntil<=g.ticks){
        // Mines yield one crystal a minute. HQs supply half a mine, so
        // losing all the deposits never locks a player out of upgrades.
        if(e.k==Mine)sources[e.side]+=2;
        if(e.k==HQ)++sources[e.side];
        if(g.producing(e))training[e.side]=true;
    }
    for(int i=0;i<g.players;++i){
        auto& s=g.team[i];
        accrue(s.crystals,s.crystalTicks,sources[i],120*ticksPerSecond);
        accrue(s.biomass,s.biomassTicks,s.held,60*ticksPerSecond);

        // One charge for the whole side, regardless of factory count.
        // Pause the timer while all queues are idle, stalled or rebooting.
        s.boosting=false;
        if(!training[i])continue;
        if(!s.boostTicks&&s.biomass>=biomassCost){
            s.biomass-=biomassCost;
            s.boostTicks=boostDuration;
        }
        if(s.boostTicks){
            s.boosting=true;
            --s.boostTicks;
        }
    }
}
}
