// Included in main.cpp inside namespace riven.
void App::battalionAction(int id){
    auto& ui=battalion;
    if(id==BattalionClose){
        ui={};regiments=false;buttons.clear();return;
    }
    if(menu||paused||help||game.winner>=0||game.bots[0]||game.practice||school.active()){
        notify("Battalions are available in solo battles outside training.");
        return;
    }
    if(id==BattalionOpen){
        regiments=true;ui.open=true;quickTrain=0;drag=None;objectiveKey=false;
        id=BattalionSlot+ui.slot;
    }
    if(!ui.open&&regiments&&id>BattalionSlot&&id<=BattalionSlot+9)ui.open=true;
    if(!ui.open)return;
    auto& draft=ui.draft;
    buttons.clear();
    if(ui.renaming){
        if(id!=BattalionRename)return;
        if(ui.edit.find_first_not_of(' ')==string::npos){ui.note="Enter a name first.";return;}
        draft.name=ui.edit;ui.renaming=false;ui.note="Name changed. Save the plan to keep it.";
        return;
    }
    if(id>BattalionSlot&&id<=BattalionSlot+9){
        ui.slot=id-BattalionSlot;ui.page=0;
        auto& live=game.officer.battalions[ui.slot];
        draft={};
        if(live.active()){
            draft=live;ui.note="Active. Deploy again to apply changes. Save plan keeps them for future battles.";
        }else if((!testing||isolatedSaves)&&loadBattalionPlan(profiles.active,ui.slot,draft)){
            ui.note="Saved plan ready. Deploy when you want to start training.";
        }else{
            draft.name="Battalion "+std::to_string(ui.slot);
            ui.note="Set targets or try North guard. Deploy uses the existing group and trains missing units.";
        }
        return;
    }
    if(id==BattalionRename){
        ui.renaming=true;ui.edit.clear();ui.note="Type up to 20 letters, numbers, spaces or dashes. Enter accepts. Esc cancels.";
    }else if(id==BattalionSample){
        draft={};draft.name="North guard";draft.goal[Tank]=15;draft.goal[Truck]=5;draft.goal[Engineer]=3;
        draft.patrol=1;ui.page=0;ui.note="North guard patrols the northern sector. Save the plan or deploy it in this battle.";
    }else if(id==BattalionReset){
        draft.goal={};ui.note="Targets cleared in the draft. Deployed units stay in play.";
    }else if(id==BattalionCopy||id==BattalionApply){
        vector<int> members;
        BattalionPlan copy=draft;copy.goal={};
        for(int i:groups[ui.slot])if(auto* e=game.get(i);e&&!e->side&&!e->wing&&!e->experimental&&
            battalionKind(e->k)&&(!e->duty.slot||e->duty.slot==ui.slot)){
            // A member under another refill officer cannot fill two quotas.
            bool other=false;
            for(int n=1;n<=9;++n)if(n!=ui.slot&&game.officer.wanted[n][e->k]&&
                std::find(groups[n].begin(),groups[n].end(),i)!=groups[n].end())other=true;
            if(other)continue;
            copy.goal[e->k]=min(99,copy.goal[e->k]+1);
            members.push_back(i);
        }
        if(id==BattalionApply){
            ui.note=game.deployBattalion(ui.slot,draft,members)?
                "Deployed. Recall group "+std::to_string(ui.slot)+" in battle. Save plan keeps a copy for future battles.":
                "Set at least one target and a name before deploying.";
        }else if(copy.total()){
            draft=copy;ui.note="Copied eligible units in this group. Deploy to maintain this mix.";
        }else ui.note="Select your units and press Ctrl + "+std::to_string(ui.slot)+" in battle to save this group first.";
    }else if(id==BattalionLoad){
        ui.note=(!testing||isolatedSaves)&&loadBattalionPlan(profiles.active,ui.slot,draft)?
            "Loaded the saved plan. Deploy to activate.":"No readable plan saved in this profile slot.";
    }else if(id==BattalionSave){
        if(!draft.valid()){ui.note="Set at least one target and a name before saving.";return;}
        ui.note=(!testing||isolatedSaves)&&saveBattalionPlan(profiles.active,ui.slot,draft)?
            "Plan saved to this profile. Deploy to activate in this battle.":"Could not save the plan. Check local storage.";
    }else if(id==BattalionStop){
        game.dismissBattalion(ui.slot);
        ui.note="Standing orders stopped. Existing jobs finish normally. The saved plan stays available.";
    }else if(id>=BattalionPage&&id<BattalionPage+3)ui.page=id-BattalionPage;
    else if(id>=BattalionRule&&id<BattalionRule+5)draft.rule=Engagement(id-BattalionRule);
    else if(id>=BattalionRoute&&id<BattalionRoute+5)draft.patrol=id-BattalionRoute;
    else if(id>=BattalionRank&&id<BattalionRank+3)draft.priority=id-BattalionRank;
    else if(id==BattalionLower||id==BattalionRaise)draft.withdraw=clamp(draft.withdraw+(id==BattalionLower?-10:10),0,80);
    else if(id==BattalionSpend||id==BattalionProtect)draft.reserve=clamp(draft.reserve+(id==BattalionSpend?-250:250),0,10000);
    else if(id>=BattalionDecrease&&id<BattalionIncrease+24){
        int& n=draft.goal[battalionMenu[(id-BattalionDecrease)%24]];
        n=clamp(n+(id<BattalionIncrease?-1:1)*(held(VK_SHIFT)?5:1),0,99);
    }
}
void App::battalionKey(int code){
    auto& ui=battalion;
    if(ui.renaming){
        if(code==VK_ESCAPE){ui.renaming=false;ui.note="Current name kept.";}
        else if(code==VK_RETURN)battalionAction(BattalionRename);
        else if(code==VK_BACK&&!ui.edit.empty())ui.edit.pop_back();
        return;
    }
    if(code==VK_ESCAPE||code=='F'||code=='G')battalionAction(BattalionClose);
    if(code>='1'&&code<='9')battalionAction(BattalionSlot+code-'0');
    if(code==VK_LEFT||code==VK_RIGHT)battalionAction(BattalionPage+(ui.page+(code==VK_LEFT?2:1))%3);
    if(code==VK_RETURN)battalionAction(BattalionApply);
}
