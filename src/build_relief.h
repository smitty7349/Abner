// Included in orders.cpp inside namespace riven.
// A death releases the unit, not its automatic construction contracts.
// A player override (Stop, a new move or a cancelled site) removes orders
// before this point, so it cannot cause an unwanted replacement.
void Game::saveBuildOrders(Entity& worker){
    if(worker.k!=Engineer||worker.side||worker.wing||bots[0]||practice||privateDuel||!combatRewards)return;
    size_t before=buildReserve.size();
    for(const auto& o:worker.orders){
        if(!o.construction||!o.autoBuild||o.pulse>=0)continue;
        if(o.focus){
            auto* site=get(o.focus);
            if(!site||site->side||site->mobile()||site->progress>=1)continue;
        }else if(o.planned==MeshCount)continue;
        buildReserve.push_back(o);
    }
    worker.orders.clear();
    if(buildReserve.size()>before){
        recovery.eventTick=ticks;
        recovery.message="Engineer lost. Auto crew kept "+std::to_string(buildReserve.size()-before)+" build orders.";
    }
}

// An explicit order on a waiting footprint assigns that job to the
// chosen engineer. Preserve earlier orders and keep this one private.
bool Game::takeWaitingSite(Entity& worker,V point){
    if(worker.side||worker.k!=Engineer||!worker.up()||worker.reboot||worker.partner||worker.wave||
       worker.disabledUntil>ticks||worker.boarding()||worker.orders.size()>=maxBuilderOrders)return false;
    for(auto at=buildReserve.begin();at!=buildReserve.end();++at){
        if(at->planned==MeshCount)continue;
        V offset=point-at->p,size=footprint(at->planned);
        if(fabsf(offset.x)>size.x||fabsf(offset.z)>size.z)continue;
        worker.orders.push_back(*at);
        worker.orders.back().autoBuild=false;
        worker.finishedTick=-1;
        buildReserve.erase(at);
        if(buildReserve.empty())stopBuildRecovery();
        return true;
    }
    return false;
}

// A previously paid foundation is already a reservation. Pass its ID
// through unchanged so industry() resumes progress without paying again.
void Game::assignBuildReserve(Entity& worker){
    size_t next=0;
    while(next<buildReserve.size()&&worker.orders.size()<maxBuilderOrders){
        const auto& job=buildReserve[next++];
        if(job.focus){
            auto* site=get(job.focus);
            if(!site||site->side||site->progress>=1||siteBuilder(*site))continue;
            site->builder=worker.id;
        }
        worker.orders.push_back(job);
        worker.finishedTick=-1;
    }
    buildReserve.erase(buildReserve.begin(),buildReserve.begin()+next);
}

void Game::stopBuildRecovery(){
    buildReserve.clear();
    // A spare may have become available before the replacement finished.
    // Withdraw just this job, preserving any player orders behind it.
    for(auto& base:all)if(!base.side&&base.k==HQ&&base.hp>0){
        auto& q=base.queue;
        auto job=std::find_if(q.begin(),q.end(),[](auto& j){return j.replacement;});
        if(job==q.end())continue;
        bool front=job==q.begin();
        if(front&&base.built>=0)team[0].metal+=job->cost();
        q.erase(job);
        if(front){
            base.built=q.empty()?0.f:-1.f;
            base.ticket=q.empty()?0:++nextTicket;
            schedule();
        }
        return;
    }
}

void Game::dispatchBuildReserve(){
    if(buildReserve.empty())return;
    // Another engineer can explicitly resume a paid site while relief is
    // waiting on the grid. Never take that job back or replace a dead site.
    buildReserve.erase(std::remove_if(buildReserve.begin(),buildReserve.end(),[&](const Order& o){
        if(!o.focus)return false;
        auto* site=get(o.focus);
        return !site||site->side||site->progress>=1||siteBuilder(*site);
    }),buildReserve.end());
    while(!buildReserve.empty()){
        Entity* nearest=nullptr;
        V p=buildReserve.front().p;
        for(auto& w:all)if(w.k==Engineer&&!w.side&&!w.wing&&w.assist&&!w.partner&&
            w.disabledUntil<=ticks&&idle(w)&&(!nearest||sq(w.p-p)<sq(nearest->p-p)))nearest=&w;
        if(!nearest)break;
        assignBuildReserve(*nearest);
    }
    if(buildReserve.empty()){stopBuildRecovery();return;}

    // Pay for one engineer at a time through the normal production queue.
    // A manually queued engineer gets the first opportunity to take over.
    for(auto& base:all)if(base.k==HQ&&!base.side&&!base.wing&&base.up()){
        if(base.reboot||base.disabledUntil>ticks)return;
        if(std::any_of(base.queue.begin(),base.queue.end(),[](auto& j){return j.kind==Engineer;}))return;
        if(enqueue(base,Engineer).empty()){
            base.queue.back().replacement=true;
            recovery.eventTick=ticks;
            recovery.message="HQ queued a relief engineer for "+std::to_string(buildReserve.size())+
                " sites. H to manage retries.";
        }
        return;
    }
}
