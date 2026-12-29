// Selection changes never alter a saved regiment or send orders.
void App::typeAction(int id){
    if(menu||paused||game.winner>=0||help||profile.open||conditions)return;
    if(id==TypePrev||id==TypeNext){
        typePage=max(0,typePage+(id==TypePrev?-1:1));return;
    }
    if(id==UpgradeSelected||id==CancelSelected){
        auto* lead=first();
        if(!lead||selected.size()<2||!trainedUnit(lead->k)||build||planner.open())return;
        if(id==CancelSelected){
            int canceled=0;
            for(int n:selected)if(auto* u=game.get(n);u&&!u->side&&u->k==lead->k&&u->upgradePending){
                u->upgradePending=false;++canceled;
            }
            notify(std::to_string(canceled)+" pending upgrades canceled.");return;
        }
        int before=game.team[0].completedUpgrades;
        auto upgrades=selectedUpgrades(true);
        if(!upgrades.count){
            string reason=game.upgradeBlock(*lead);
            notify(reason.empty()?"No new upgrades available.":reason);return;
        }
        notify(std::to_string(game.team[0].completedUpgrades-before)+" upgraded to full HP    /    "+
            std::to_string(upgrades.pending)+" waiting for resources");
        return;
    }
    vector<int> next;
    if(id==TypeBack){
        for(int n:typeSource)if(auto* u=game.get(n);u&&!u->side&&u->up())next.push_back(n);
        typeSource.clear();typeSubset.clear();
    }else{
        bool map=id>=TypeEverywhere;
        int kind=id-(map?TypeEverywhere:TypeOnly);
        if(kind<0||kind>=MeshCount)return;
        if(map){
            for(auto& u:game.all)if(!u.side&&u.up()&&u.k==kind)next.push_back(u.id);
        }else{
            for(int n:selected)if(auto* u=game.get(n);u&&!u->side&&u->up()&&u->k==kind)next.push_back(n);
        }
        if(next.empty()){notify("No deployed units of this type.");return;}
        if(next!=selected){
            if(typeSubset!=selected||typeSource.empty())typeSource=selected;
            typeSubset=next;
        }
    }
    if(!next.empty())selected=std::move(next);
    build=idleOpen=placingPass=false;strikePick=StrikePick::Closed;
    ghost=-1;drag=None;quickTrain=relocating=typePage=0;planner={};buttons.clear();
}
UpgradeBatch App::selectedUpgrades(bool commit){
    auto* lead=first();
    UpgradeBatch total;
    if(!lead||!trainedUnit(lead->k))return total;
    for(int n:selected)if(auto* u=game.get(n);u&&u->up()&&(u->side||u->k!=lead->k))return {};
    for(int n:selected){
        auto* u=game.get(n);
        if(!u||!u->up())continue;
        ++total.sites;
        if(u->upgradePending){++total.pending;continue;}
        if(!game.upgradeBlock(*u).empty())continue;
        ++total.count;total.cost+=u->upgradeCost();
        if(game.career.enabled)total.crystals+=crystalCost(*u);
        if(commit){
            game.upgrade(*u);
            if(u->upgradePending)++total.pending;
        }
    }
    return total;
}
