// Command shortcuts use the same game actions and production limits as the HUD.
void App::freshSelection(){
    panelsExpanded=false;lastGroupPick=0;
    typeSource.clear();typeSubset.clear();typePage=0;
    // A second input can arrive before the first frame of a new selection.
    buttons.clear();
}
bool App::mobileGroup()const{
    if(selected.size()<2||!canHidePanels())return false;
    // Leave production controls in place for factories and mixed building selections.
    int active=0;
    for(auto& u:game.all)if(!u.side&&u.active()&&chosen(u.id)){
        if(!u.mobile())return false;
        ++active;
    }
    return active>=2;
}
void App::resetControls(){
    battalion={};
    cleanView=false;allyIndex=0;
    freshSelection();
    regiments=keysOn=objectiveKey=worksOpen=stasis=combined=false;quickTrain=keyIndex=0;spacePanel={};passengers={};
}
bool App::keyboardFocus(int code){
    if(code==VK_F12){
        keysOn=!keysOn;keyIndex=0;drag=None;quickTrain=0;objectiveKey=false;
        return true;
    }
    if(!keysOn)return false;
    if(code==VK_ESCAPE){keysOn=false;return true;}
    int direction=0;
    if(code==VK_TAB)direction=held(VK_SHIFT)?-1:1;
    else if(code==VK_LEFT||code==VK_UP)direction=-1;
    else if(code==VK_RIGHT||code==VK_DOWN)direction=1;
    int count=int(buttons.size());
    if(!count)return true;
    keyIndex=clamp(keyIndex,0,count-1);
    if(direction){
        for(int i=0;i<count;++i){
            keyIndex=(keyIndex+count+direction)%count;
            if(buttons[keyIndex].id)break;
        }
    }else if(code==VK_RETURN||code==VK_SPACE){
        int id=buttons[keyIndex].id;
        keysOn=false;
        if(id){
            if(link.open)link.action(id);else action(id);
            buttons.clear();
        }
    }
    return true;
}
int App::groupSize(int index,bool readyOnly){
    int count=0;
    for(int id:groups[index])if(auto* u=game.get(id);u&&!u->side&&(!readyOnly||u->active()))++count;
    return count;
}
int App::quota(int index)const{
    int total=0;
    for(int n:game.officer.wanted[index])total+=n;
    return total;
}
static bool replaceable(Kind k){
    return trainedUnit(k)&&!flagship(k)&&k!=Engineer&&k!=Ferry;
}
void App::setQuota(int index,bool enabled){
    game.dismissBattalion(index);
    auto& target=game.officer.wanted[index];
    target.fill(0);
    // Never destroy or refund an already placed job when a roster changes.
    for(auto& site:game.all)if(!site.side)for(auto& job:site.queue)if(job.squad==index)job.squad=0;
    if(enabled)for(int id:groups[index])if(auto* u=game.get(id);u&&!u->side&&!u->duty.slot&&replaceable(u->k)){
        bool shared=false;
        for(int n=1;n<=9;++n)if(n!=index&&game.officer.wanted[n][u->k]&&
            std::find(groups[n].begin(),groups[n].end(),id)!=groups[n].end())shared=true;
        if(!shared)++target[u->k];
    }
}
void App::selectGroup(int index,bool add){
    vector<int> next=add?selected:vector<int>{};
    Entity* lead=nullptr;
    for(int id:groups[index])if(auto* u=game.get(id);u&&!u->side&&u->active()){
        if(!lead)lead=u;
        if(std::find(next.begin(),next.end(),id)==next.end())next.push_back(id);
    }
    if(!lead){notify("No deployed members. Select units and press Ctrl + "+std::to_string(index)+".");return;}
    freshSelection();
    selected=std::move(next);strikePick=StrikePick::Closed;placingPass=false;planner={};
    ghost=-1;build=idleOpen=regiments=false;quickTrain=0;relocating=0;
    if(!add)v.focus(lead->p);
    message="Group "+std::to_string(index)+"    /    "+std::to_string(selected.size())+" selected    /    ; then a letter to dispatch";
    notice=3;
}
bool App::groupAction(int id){
    if(id==CombinedUse){
        combined=!combined;
        if(combined)historyError=!Link::readArmies(profiles.active,networkHistory);
        buttons.clear();return true;
    }
    if(id==Works){
        if(worksOpen||(!menu&&first()&&first()->k==Factory&&!first()->experimental&&first()->up())){
            worksOpen=!worksOpen;buttons.clear();drag=None;notice=0;
        }
        return true;
    }
    if(id==ChooseStasis){
        if(!placingPulse())action(PlacePulse);
        if(placingPulse())stasis=!stasis;
        return true;
    }
    if(id>=MakePulse&&id<=ClearKit){
        auto* site=first();
        if(!worksOpen||!site||site->side||site->k!=Factory)return true;
        if(id==ClearKit){
            if(!site->fabrication.empty())site->fabrication.pop_back();
            if(site->fabrication.empty())site->fabricating=0;
            notice=0;return true;
        }
        auto why=game.fabricate(*site,id-MakePulse);
        if(!why.empty())notify(why);
        else{message=id==MakeFlak?"Flak truck added to the vehicle queue.":"Three kits queued. Metal is charged on completion.";notice=3;audio(1);}
        return true;
    }
    if(id==StoreTroops||id==ReleaseTroops){
        auto* depot=first();
        if(!depot||depot->side||depot->k!=Depot||!depot->up())return true;
        int n=game.shelter(*depot,id==ReleaseTroops);
        message=n?std::to_string(n)+(id==ReleaseTroops?" deployed.":" sheltered. Power stays in use."):
            id==ReleaseTroops?"The barracks are empty.":"Bring idle, unpaired ground vehicles into the service ring. Check capacity.";
        notice=4;return true;
    }
    if(id==Multiplayer){if(menu){link.enter(profiles.active);buttons.clear();}return true;}
    if(id>=0)return false;
    if(id==Armies){
        regiments=!regiments;quickTrain=0;drag=None;buttons.clear();objectiveKey=false;
        return true;
    }
    if(id==OfficerEconomy)game.officer.economy=!game.officer.economy;
    if(id==OfficerRepair)game.officer.repairs=!game.officer.repairs;
    if(id>=GroupShape&&id<GroupShape+5)game.officer.formation=id-GroupShape;
    if(id>=GroupRecall+1&&id<=GroupClear+9){
        int index=(id-GroupRecall)%10,kind=id-index;
        auto& list=groups[index];
        if(kind==GroupRecall)selectGroup(index,false);
        else if(kind==GroupRefill)setQuota(index,!quota(index));
        else if(kind==GroupClear){list.clear();setQuota(index,false);}
        else if(kind==GroupAdd||kind==GroupSave){
            vector<int> next;
            if(kind==GroupAdd)for(int n:list)if(auto* u=game.get(n);u&&!u->side)next.push_back(n);
            for(int n:selected)if(auto* u=game.get(n);u&&!u->side&&u->active()&&
                std::find(next.begin(),next.end(),n)==next.end())next.push_back(n);
            if(next.empty()){notify("Select friendly units first.");return true;}
            list=std::move(next);setQuota(index,false);
            message="Group "+std::to_string(index)+" saved    /    "+std::to_string(list.size())+" members";
            notice=3;
        }
    }
    return true;
}
void App::sendToPost(int index,bool append){
    if(index<0||index>=int(game.beacons.size())){notify("That outpost is not on this map.");return;}
    bool prior=queueMode;queueMode=append||prior;
    V point=v.miniPoint(game.beacons[index].p);
    order(point,point,false,true);
    queueMode=prior;
}
void App::followLeader(){
    const bool network=strategy.commanding();
    auto* leader=pick(mouse,true,network?strategy.ally.seat():0);
    if(!leader||selected.empty()||(selected.size()==1&&chosen(leader->id))){
        string helpText="Select escorts, hover a friendly mobile leader and press Shift+F";
        if(network){strategy.ally.feedback=helpText;strategy.room.feedbackTime=3;}
        else notify(helpText);
        return;
    }
    if(network){
        roomOrder(partnerFollow,leader->p,leader->id);
        if(strategy.ally.hosting&&!strategy.ally.lastOrder)return;
        strategy.room.page=0;
    }else{
        const auto result=game.followGroup(0,leader->id,selected);
        if(!result.added){notify(result.error);return;}
        for(int id:selected)if(auto* u=game.get(id);u&&game.following(*u)==leader)completed.erase(id);
        ping=leader->p;pingTime=1;
        message=std::to_string(result.added)+" following "+leader->title()+"    /    Move the leader";
        notice=3;audio(1);
        if(game.practice)practicedOrders=true;
    }
    // Only the leader takes the next move. Sending that order to everybody
    // would replace all the escorts we just established.
    freshSelection();selected={leader->id};quickTrain=0;idleOpen=false;
}
bool App::commandKey(int code,bool ctrl,bool shift){
    if(battalion.open){battalionKey(code);return true;}
    if(ctrl&&shift&&code=='G'&&!worksOpen&&!objectiveKey){action(BattalionOpen);return true;}
    if(code>=VK_NUMPAD0&&code<=VK_NUMPAD9)code=code-VK_NUMPAD0+'0';
    int n=code>='1'&&code<='9'?code-'0':0;
    if(worksOpen){
        if(n&&n<=3)action(MakePulse+n-1);
        if(code==VK_BACK)action(ClearKit);
        if(code==VK_ESCAPE||code=='K')action(Works);
        return true;
    }
    if(objectiveKey){
        if(code==VK_SHIFT||code==VK_CONTROL)return true;
        objectiveKey=false;notice=0;
        if(code>='A'&&code<='T')sendToPost(code-'A',shift);
        return true;
    }
    if(n&&ctrl){quickTrain=0;return groupAction((shift?GroupAdd:GroupSave)+n);}
    if(code=='F'&&!ctrl&&shift&&!regiments&&!build&&!planner.open()&&!relocating&&
       !aimingNuke()&&!aimingSatellite()&&!drag){followLeader();return true;}
    if(code=='F'&&!ctrl){action(Armies);return true;}
    if(regiments){
        if(n)selectGroup(n,shift);
        if(code==VK_ESCAPE)action(Armies);
        if(code=='R')action(OfficerRepair);
        if(code=='E')action(OfficerEconomy);
        if(code==VK_LEFT||code==VK_RIGHT)
            action(GroupShape+(game.officer.formation+(code==VK_LEFT?4:1))%5);
        return true;
    }
    if(ctrl){
        if(code=='U'){action(shift?UpgradeAll:Upgrade);return true;}
        if(code=='B'){action(AutoBuild);return true;}
        if(code=='A'){action(All);return true;}
        if(code=='G'){
            if(auto* u=first())typeAction(TypeEverywhere+u->k);
            else notify("Select a unit first, then press Ctrl+G.");
            return true;
        }
        if(code=='E'||code=='Z'||code=='C'||code=='V'){
            vector<int> next;
            for(auto& u:game.all)if(!u.side&&u.up()&&
                (code=='E'?u.k==Engineer:
                trainedUnit(u.k)&&u.k!=Engineer&&u.k!=Ferry&&
                (code=='Z'?(u.type().domain==Land||u.k==Raider||u.k==ShieldPack):
                 code=='C'?(u.type().domain==Sea||u.k==Leviathan||u.k==LandingShip||u.k==Sweeper):u.plane())))next.push_back(u.id);
            if(next.empty()){notify("No matching units deployed.");return true;}
            action(Back);freshSelection();idleOpen=false;selected=std::move(next);return true;
        }
    }
    if(!planner.open()&&!aimingSatellite()&&!aimingNuke()&&!relocating){
        auto* site=first();
        if(site&&site->k==Factory&&!site->experimental&&code=='K'){action(Works);return true;}
        if(site&&site->k==Depot&&(code=='U'||code=='J')){action(code=='J'?StoreTroops:ReleaseTroops);return true;}
        if(code=='K'&&(shift?(!placingPulse()||!stasis):(stasis&&placingPulse()))){action(ChooseStasis);return true;}
        if(code==VK_OEM_1&&site&&!build){
            objectiveKey=true;quickTrain=0;message="Send orders    /    Press A to "+string(1,char('A'+game.beacons.size()-1))+"    /    Shift to append    /    Esc cancels";notice=60;
            return true;
        }
        if(build&&site&&placingPulse()&&n){pulseBatch=n;return true;}
        if(build&&site&&!placingPulse()){
            if(code=='B'&&site->k==Engineer&&!site->partner){action(AssistBuild);return true;}
            int slot=n?n:code=='0'?10:code==VK_OEM_MINUS?11:code==VK_OEM_PLUS?12:0;
            if(slot){
                if(site->fixed&&slot==1)action(Buy+Engineer);
                else if(!site->fixed||slot==2)action(Construct+Mine+slot-1);
                else notify("Train an engineer with H then 1 to unlock every building.");
                return true;
            }
            if(code==VK_RETURN&&ghost>=Mine&&ghost<=ShieldHub){
                auto sites=ghost==Mine&&site->k==Engineer?freeDeposits(game,*site,site->p,1):
                    autoSites(game,*site,Kind(ghost),1,site->p,false);
                if(sites.empty()){notify("No nearby site. Move the engineer closer or click a legal site.");return true;}
                V at=sites.front().p;
                auto why=game.place(*site,Kind(ghost),at,true,true,site->assist&&!site->partner);
                if(!why.empty()){notify(why);return true;}
                ping=at;pingTime=1;message=string(spec[ghost].name)+" queued. Enter repeats, Esc closes.";notice=3;
                return true;
            }
        }
        if(code=='0'&&site&&quickTrain==site->id&&menuSlots(site->k)==10)n=10;
        if(n&&site&&quickTrain==site->id&&producer(site->k)){
            if(site->experimental&&n<=2){action(Buy+(n==1?Arty:Tank));quickTrain=site->id;}
            else if(!site->experimental&&n<=menuSlots(site->k)){
                auto job=menuOrder(site->k,n-1);
                // Retain the one-key empty and loaded production shortcuts.
                bool picker=transport(job.kind)&&(site->k==Yard||site->k==Field);
                action(job.loaded?int(BuyLoaded):picker?int(BuyEmpty):Buy+job.kind);quickTrain=site->id;
            }else notify("Choose a numbered recipe or press Esc to recall groups.");
            return true;
        }
        if(code=='H'||code=='Z'||code=='C'||code=='V'){
            Kind k=code=='H'?HQ:code=='Z'?Factory:code=='C'?Yard:Field;
            // A displayed Z1 must use this production line. A second Z still cycles.
            if(k==Factory&&site&&site->k==Factory&&site->up()&&quickTrain!=site->id){
                for(auto& other:game.all)if(!other.side&&other.k==Factory&&other.up()&&other.experimental!=site->experimental){
                    quickTrain=site->id;return true;
                }
            }
            action(k==HQ?int(Center):Scout+40+(k-Factory));
            if(auto* b=first();b&&b->k==k)quickTrain=b->id;
            return true;
        }
        if(code==VK_BACK&&site&&producer(site->k)){action(Cancel);return true;}
    }
    if(n){selectGroup(n,shift);return true;}
    return false;
}
void App::fieldOfficer(){
    auto& desk=game.officer;
    for(auto [index,id]:desk.arrivals){
        Entity* leader=nullptr;
        for(int n:groups[index])if(auto* u=game.get(n);u&&!u->side&&u->up()&&u->mobile()){leader=u;break;}
        auto* unit=game.get(id);
        if(!unit||unit->side)continue;
        groups[index].push_back(id);
        if(unit->duty.slot)continue; // The battalion follows the moving leader itself.
        if(leader&&!unit->wave&&unit->orders.empty()&&game.access(unit->k,unit->p,leader->p)==Access::Direct)
            game.command(*unit,leader->p);
    }
    desk.arrivals.clear();
    if(game.ticks%ticksPerSecond||game.opener.active||game.winner>=0||game.practice)return;
    auto& t=game.team[0];
    for(int index=1;index<=9;++index){
        if(!quota(index))continue;
        auto missing=desk.wanted[index];
        for(int id:groups[index])if(auto* u=game.get(id);u&&!u->side)--missing[u->k];
        for(auto& site:game.all)if(!site.side&&site.hp>0)
            for(auto& job:site.queue)if(job.squad==index)--missing[job.kind];
        for(auto& site:game.all)if(!site.side&&site.up()&&site.k>=Factory&&site.k<=Field&&
                !site.experimental&&!site.repeat&&site.queue.empty()&&!site.reboot&&!site.upgradePending){
            for(int i=0;i<slotsFor(site.k);++i){
                auto k=product(site.k,i);
                if(missing[k]<=0||!replaceable(k)||t.metal<max(200,game.battalionReserve())+spec[k].cost||t.freePower()<drain(k))continue;
                if(game.enqueue(site,k,true).empty()){site.queue.back().squad=index;return;}
            }
        }
    }
    if(!desk.repairs&&!desk.economy)return;
    int deposits=0;
    bool pending=std::any_of(game.buildReserve.begin(),game.buildReserve.end(),[](const Order& o){
        return o.planned==Mine||o.planned==Power;
    });
    for(auto& b:game.all)if(!b.side&&b.hp>0){
        deposits+=b.k==Mine;
        if((b.k==Mine||b.k==Power)&&b.progress<1)pending=true;
        for(auto& o:b.orders)if(o.planned==Mine||o.planned==Power)pending=true;
    }
    for(auto& u:game.all)if(!u.side&&u.k==Engineer&&u.assist&&!u.partner&&game.idle(u)){
        if(desk.repairs){
            Entity* best=nullptr;float nearDist=36;
            for(auto& b:game.all)if(!b.side&&b.up()&&!b.mobile()&&b.hp<b.type().hp&&dist(u.p,b.p)<nearDist){
                best=&b;nearDist=dist(u.p,b.p);
            }
            if(best&&game.command(u,best->p,false,best->id))return;
        }
        if(!desk.economy||pending)continue;
        Kind k=t.freePower()<3?Power:Mine;
        if((k==Mine&&deposits>=8)||t.metal<max(200,game.battalionReserve())+spec[k].cost)continue;
        auto sites=autoSites(game,u,k,1,u.p,false);
        if(!sites.empty()&&dist(u.p,sites[0].p)<=48&&game.stamp(u,sites,true,true,true).empty())return;
    }
}
