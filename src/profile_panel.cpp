#include "app.h"

namespace riven {
void App::syncOutposts(){
    if(!menu||game.mode!=MatchMode::Frontier||menuRules().outposts==int(game.beacons.size()))return;
    // Rebuild the deployment preview without closing an open profile picker.
    game.reset(game.mode,menuRules());
    r.bakeScenery(game);
}

void App::setRule(int index,int value){
    auto& settings=menuRules();
    auto f=ruleField(game.mode,settings,index);
    ruleEdit={};
    settings.*f.member=clamp(value,f.lo,f.hi);
    // Shortening the clock can also shorten recovery or cap a hold target.
    if(index==MinutesRule)for(int other:{RecoveryRule,ScoreRule}){
        auto bound=ruleField(game.mode,settings,other);
        if(settings.*bound.member>bound.hi){
            settings.*bound.member=bound.hi;
            ruleEdit.note=string(bound.title)+" adjusted to fit the time limit.";
        }
    }
    saveProfiles();
}

bool App::commitRule(){
    auto& edit=ruleEdit;
    if(edit.field<0)return true;
    if(edit.digits.empty()){edit={};return true;}
    auto f=ruleField(game.mode,menuRules(),edit.field);
    int value=std::stoi(edit.digits);
    if(value<f.lo||value>f.hi){edit.invalid=true;return false;}
    setRule(edit.field,value);
    return true;
}

void App::ruleAction(int id){
    if(!menu||profile.open||help)return;
    if(id==RulesDefault){
        menuRules()=game.nav.colossal?colossalDefaults:defaultMatches()[int(game.mode)];
        syncOutposts();
        ruleEdit={};ruleEdit.note=string(modeName(game.mode))+" defaults restored.";
        saveProfiles();return;
    }
    if(!commitRule())return;
    if(id>=OutpostChoice&&id<OutpostChoice+int(outpostChoices.size())){
        if(game.mode!=MatchMode::Frontier)return;
        auto& settings=menuRules();
        settings.outposts=outpostChoices[id-OutpostChoice];
        int maximum=ruleField(game.mode,settings,ScoreRule).hi;
        ruleEdit={};
        if(settings.points>maximum){
            settings.points=maximum;
            ruleEdit.note="Point target lowered to "+std::to_string(maximum)+" for this outpost count.";
        }
        syncOutposts();
        saveProfiles();return;
    }
    int index=id-(id>=RuleMore?RuleMore:id>=RuleValue?RuleValue:RuleLess);
    if(index<0||index>=RuleCount)return;
    auto& settings=menuRules();
    auto f=ruleField(game.mode,settings,index);
    if(id>=RuleValue&&id<RuleMore){ruleEdit={};ruleEdit.field=index;return;}
    int step=id>=RuleMore?f.step:-f.step;
    if(index==MinutesRule&&settings.minutes==0&&step>0)step=max(step,settings.recovery);
    setRule(index,settings.*f.member+step);
}

void App::ruleKey(int code){
    auto& edit=ruleEdit;
    if(code==VK_ESCAPE){edit={};return;}
    if(code==VK_RETURN){commitRule();return;}
    if(code==VK_BACK){
        if(!edit.digits.empty())edit.digits.pop_back();
        edit.invalid=false;return;
    }
    if(code==VK_UP||code==VK_DOWN){
        ruleAction((code==VK_UP?RuleMore:RuleLess)+edit.field);return;
    }
    if(code>=VK_NUMPAD0&&code<=VK_NUMPAD9)code=code-VK_NUMPAD0+'0';
    if(code>='0'&&code<='9'){
        if(edit.invalid||edit.digits=="0")edit.digits.clear();
        edit.invalid=false;
        if(edit.digits.size()<6)edit.digits+=char(code);
    }
}

MatchMode App::planMode()const{
    if(menu&&page==FrontPage::Campaign)return operations[mission].mode;
    if(menu&&page==FrontPage::Conquest)return careers[profiles.active].world.mode(province);
    return game.mode;
}
OpeningProfile& App::openingSettings(){
    if(menu&&page==FrontPage::Title)return profiles.current();
    return profiles.plan(planMode());
}
int App::profileLayout(){
    int slot=openingSettings().layout;
    if(slot==4)return -1;
    if(slot)return slot-1;
    for(int i=0;i<int(library.bases.size());++i)
        if(!library.bases[i].empty())return i;
    return -1;
}

void App::startProfile(){
    int slot=profileLayout();
    game.beginOpening(openingSettings(),slot<0?Layout{}:library.bases[slot]);
    if(game.opener.active){
        message=profiles.current().name+"    /    Auto opening started. Press O for progress or to stop.";
        notice=5;
    }
}

void App::rememberOpening(bool automatic){
    if(strategy.drill||strategy.custom())return;
    if(school.active())return;
    auto& p=openingSettings();
    if(menu||profile.recorded||game.practice||game.voyage.active()||game.bots[0]||(automatic&&(!p.remember||profile.checked)))return;
    if(automatic)profile.checked=true;
    if(!game.saveOpening(p,automatic)){
        if(!automatic)profile.note="Give your own build, training or upgrade orders in the first five minutes.";
        return;
    }
    profile.recorded=true;
    profile.page=0;
    profile.extras=game.opener.used||!p.useLearned||p.useSteps;
    profile.note=profile.extras?"Your choices are saved for future openings.":"Opening saved. Your typical order is selected.";
    if(automatic){message=profile.note;notice=4;}
    saveProfiles();
}

void App::profileChar(int c){
    if(!profile.renaming||profile.draft.size()>=18)return;
    if((c>='A'&&c<='Z')||(c>='a'&&c<='z')||(c>='0'&&c<='9')||
       (c==' '&&!profile.draft.empty())||c=='_'||c=='-'||c=='.')profile.draft+=char(c);
}

void App::profileAction(int id){
    restCamera();
    auto& ui=profile;
    auto& p=openingSettings();
    if(id==ProfilePanel){
        if(game.winner>=0||paused||help||(!menu&&game.practice)||school.active())return;
        ui.editing=ui.confirmScope=false;
        drag=None;ui.open=true;ui.page=0;ui.confirmForget=false;ui.note.clear();
        return;
    }
    if(!ui.open)return;
    ui.note.clear();
    if(id!=ProfileScope)ui.confirmScope=false;
    if(id!=ProfileForget)ui.confirmForget=false;
    if(ui.renaming){
        if(id==ProfileClose){ui.renaming=false;return;}
        if(id!=ProfileName||ui.draft.empty()){ui.note="Enter a name and press Enter, or Esc to cancel.";return;}
        profiles.current().name=ui.draft.substr(0,ui.draft.find_last_not_of(' ')+1);
        ui.renaming=false;saveProfiles();return;
    }
    if(id==ProfileClose||id==ProfileRun){
        ui.open=false;
        buttons.clear();
        if(id==ProfileClose||(menu&&page!=FrontPage::Skirmish))return;
        if(game.opener.active){
            game.stopOpening();message=game.opener.status;notice=5;
        }else{
            if(menu)action(Start);
            if(!game.opener.active)startProfile();
        }
        return;
    }
    if(id==ProfileName){ui.renaming=true;ui.draft.clear();return;}
    if(id==ProfileBuildTab||id==ProfileExtrasTab){
        ui.extras=id==ProfileExtrasTab;ui.page=0;return;
    }
    if(id==ProfilePrev||id==ProfileNext){ui.page=max(0,ui.page+(id==ProfilePrev?-1:1));return;}
    if(id==ProfileLearn){rememberOpening(false);return;}
    if(id>=ProfileSlot&&id<ProfileSlot+3){
        if(!menu){ui.note="Switch players at deployment.";return;}
        profiles.active=id-ProfileSlot;
        province=commander().world.next();careerTab=confirm=recordIndex=frame=0;
        playing=eliteNext=false;careerNote.clear();
        if(page==FrontPage::Career)r.bakeMap(v.area);
        if(page==FrontPage::Conquest&&commander().world.planet)
            r.bakeMap(Landscape(MapId(province),commander().world.seed(province)));
        if(page==FrontPage::Campaign)mission=min(book().next(),int(operations.size())-1);
        ui.extras=false;
        syncOutposts();
    }else if(id==ProfileAuto)p.autoStart=!p.autoStart;
    else if(id==ProfileRemember)p.remember=!p.remember;
    else if(game.opener.active){ui.note="Stop Auto to change this opening.";return;}
    else if(id==ProfileScope){
        if(menu&&page==FrontPage::Title)return;
        auto mode=planMode();
        bool specific=profiles.customized(mode);
        if(specific&&!ui.confirmScope){
            ui.confirmScope=true;ui.note="Click again to delete this mode's opening and use the shared setup.";return;
        }
        profiles.customize(mode,!specific);
        ui.confirmScope=false;ui.extras=false;
        ui.note=specific?"Using your shared setup.":string("Changes now apply only to ")+modeName(mode)+".";
    }else if(id==ProfileEdit){
        ui.steps=p.steps.empty()?openingPlan(p,false):p.steps;
        if(ui.steps.size()>maxOpening)ui.steps.resize(maxOpening);
        ui.editing=true;ui.page=0;return;
    }else if(id==ProfileSteps){
        if(p.steps.empty()){profileAction(ProfileEdit);return;}
        p.useSteps=true;p.useLearned=false;ui.extras=false;
    }else if(id==ProfileQuick){
        if(p.starter&&p.autoStart&&p.remember&&p.useHabits){
            p.starter=false;ui.note="Starter force off. Your Auto and learning settings are unchanged.";
        }else{
            p.starter=p.autoStart=p.remember=p.useHabits=true;
            ui.note="Auto and learning on. Train two raiders and a tank until you teach a unit mix.";
        }
        ui.extras=true;
    }else if(id==ProfileExtras){
        p.useHabits=!p.useHabits;
    }else if(id==ProfileForget){
        if(!ui.confirmForget){ui.confirmForget=true;ui.note="Click again to clear learned openings and extra choices.";return;}
        p.history.clear();p.learned.clear();p.habits={};p.useLearned=false;ui.confirmForget=false;
        if(!menu)ui.recorded=true;
        ui.note="Opening history and extra choices cleared.";
    }else if(id==ProfileLearned){
        if(p.learned.empty()){
            if(p.habits.empty()){ui.note="Play an opening manually to learn its full order.";return;}
            p.useHabits=true;ui.extras=true;ui.page=0;
            ui.note="Your learned choices build on My targets.";saveProfiles();return;
        }
        ui.extras=false;
        p.useLearned=true;p.useSteps=false;
    }else if(id==ProfilePreset){p.useSteps=p.useLearned=false;ui.extras=false;}
    else if(id==ProfileBase)p.layout=(p.layout+1)%5;
    else if(id>=ProfileWorkerLess&&id<=ProfilePowerMore){
        int delta=(id-ProfileWorkerLess)%2?1:-1;
        if(id<=ProfileWorkerMore)p.engineers=clamp(p.engineers+delta,1,6);
        else if(id<=ProfileOreMore)p.extractors=clamp(p.extractors+delta,1,16);
        else p.reactors=clamp(p.reactors+delta,1,50);
        p.useSteps=p.useLearned=false;
    }else return;
    ui.page=0;
    saveProfiles();
}

void App::setupAction(int id){
    if(school.active()||game.practice||game.winner>=0||paused)return;
    if(id==SetupDeploy||id==SetupLive){
        if(menu!=(id==SetupDeploy)||profile.open||game.opener.active)return;
        if(menu){
            if(page!=FrontPage::Skirmish||!commitRule())return;
            action(Start);
        }
        if(!menu&&!game.opener.active)startProfile();
        return;
    }
    auto& ui=profile;
    if(!ui.editing||!ui.open)return;
    ui.note.clear();
    auto& steps=ui.steps;
    auto& p=openingSettings();
    if(id==StepCancel||id==StepSave){
        if(id==StepSave){
            if(steps.empty()||steps.front()!=Engineer)return;
            p.steps=steps;p.useSteps=true;p.useLearned=false;
            ui.note="Steps saved. Use Run Auto or deploy with setup.";saveProfiles();
        }
        ui.editing=ui.extras=false;ui.page=0;buttons.clear();return;
    }
    if(id==StepClear){steps={Engineer};ui.page=0;}
    if(id==StepUndo&&steps.size()>1)steps.pop_back();
    if(id==StepPageBack)--ui.page;
    if(id==StepPageNext)++ui.page;
    if(id>=StepAppend&&id<=StepAppend+ShieldHub-Mine+1){
        if(steps.size()>=maxOpening)ui.note="100 steps reached. Remove a step before adding more.";
        else{
            steps.push_back(id==StepAppend?Engineer:Kind(Mine+id-StepAppend-1));
            ui.page=(int(steps.size())-1)/10;
        }
    }
    if(id>=StepDelete&&id<StepEnd){
        int at=ui.page*10+id-StepDelete;
        if(at>0&&at<int(steps.size()))steps.erase(steps.begin()+at);
    }
    ui.page=clamp(ui.page,0,max(0,(int(steps.size())-1)/10));
    buttons.clear();
}
}
