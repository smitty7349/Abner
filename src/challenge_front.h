// Access the system clipboard only on an explicit copy or paste. Verification
// uses an isolated round trip and never replaces the player's clipboard.
static string testCode;
static bool copyChallenge(HWND window,const string& code){
    if(testing){testCode=code;return true;}
    const size_t bytes=(code.size()+1)*sizeof(wchar_t);
    HGLOBAL memory=GlobalAlloc(GMEM_MOVEABLE,bytes);
    if(!memory)return false;
    auto* data=static_cast<wchar_t*>(GlobalLock(memory));
    if(!data){GlobalFree(memory);return false;}
    std::copy(code.begin(),code.end(),data);data[code.size()]=0;
    GlobalUnlock(memory);
    bool copied=false;
    if(OpenClipboard(window)){
        copied=EmptyClipboard()&&SetClipboardData(CF_UNICODETEXT,memory);
        CloseClipboard();
    }
    if(!copied)GlobalFree(memory);
    return copied;
}
static bool readInviteText(HWND window,string& text){
    if(testing){text=testCode;return true;}
    if(!OpenClipboard(window))return false;
    char buffer[Challenge::maxLength+1]{};
    bool complete=false;
    if(HGLOBAL memory=GetClipboardData(CF_UNICODETEXT)){
        size_t length=min(std::size(buffer),GlobalSize(memory)/sizeof(wchar_t));
        if(auto* data=static_cast<const wchar_t*>(GlobalLock(memory))){
            for(size_t i=0;i<length;++i){
                if(!data[i]){complete=true;break;}
                if(data[i]>127)break;
                buffer[i]=char(data[i]);
            }
            GlobalUnlock(memory);
        }
    }
    CloseClipboard();
    if(complete)text=buffer;
    return complete;
}
static bool pasteChallenge(HWND window,Challenge& setup){
    string text;
    return readInviteText(window,text)&&Challenge::decode(text,setup);
}

static void deployChallenge(App& a,Challenge setup){
    if(!setup.valid())return;
    auto& g=a.game;
    g.nav.load(MapId(setup.map),setup.seed,setup.giant!=0);g.lineup(setup.lineup);
    g.difficulty=Difficulty(setup.difficulty);g.stationary=setup.fixed!=0;
    for(int i=0;i<maxSides;++i)g.bots[i]=i>0;
    a.fromTitle=false;a.page=FrontPage::Skirmish;
    a.reset(MatchMode(setup.mode),false,&setup.rules);
    a.sharing.active=true;a.profile.checked=true;
    g.career.setClimate(setup.sky,setup.light);
    if(setup.convoy)g.convoy.start();
    a.r.bake(g);a.r.bakeMap(a.v.area);
    a.menu=a.v.intro=false;a.v.center=g.nav.home(0)+V{1,-2};a.v.span=48;a.v.adjust();
    a.selected={g.find(0,HQ)->id};a.timeline.sample(g);
    a.audio(Soundtrack::Deploy);a.notice=5;
    a.message="Challenge   /   Seed "+std::to_string(setup.seed)+"   /   "+g.nav.name();
}
static void challengeAction(App& a,int id){
    if(id==ChallengeHistory&&!a.menu&&a.game.winner>=0&&a.reward.total()){
        a.action(Reset);a.action(CareerScreen);a.action(CareerTab+4);return;
    }
    if(!a.menu)return;
    auto& panel=a.sharing;
    auto& g=a.game;
    if(id==ChallengeOpen){
        if(a.page!=FrontPage::Skirmish||!a.commitRule())return;
        panel={};panel.setup=Challenge::from(g);
        panel.setup.rules=a.menuRules();panel.setup.sky=a.skies;panel.setup.light=a.daylight;
        panel.setup.convoy=g.nav.colossal&&a.convoyNext;
        panel.open=true;
    }else if(id==ChallengeRetry||id>=JumpEvent){
        auto& history=a.commander().history;
        if(a.page!=FrontPage::Career||a.careerTab!=4||a.recordIndex<0||a.recordIndex>=int(history.size()))return;
        auto& j=history[a.recordIndex];
        a.playing=false;a.replayTime=0;
        if(id>=JumpEvent){
            auto points=turningPoints(j);
            if(id-JumpEvent<int(points.size()))a.frame=points[id-JumpEvent].frame;
            return;
        }
        panel={};panel.open=true;
        if(!Challenge::decode(j.challengeCode,panel.setup)){
            panel.setup=Challenge::standard(j);
            panel.note="Older or scripted battle. Reuse this map and seed with standard skirmish rules.";
        }
    }else if(!panel.open)return;
    else if(id==ChallengeBack)panel={};
    else if(id==ChallengeSeed){
        panel.editing=!panel.editing;panel.digits.clear();panel.note.clear();
    }else if(id==ChallengePaste){
        if(pasteChallenge(a.window,panel.setup)){
            panel.editing=false;
            panel.note="Code loaded. Review the conditions before deploying.";
        }else panel.note="Paste a complete AB3-1 code. Your setup has been kept.";
    }else if(id==ChallengeCopy){
        auto code=panel.setup.encode();
        panel.note=!code.empty()&&copyChallenge(a.window,code)?
            "Copied. Share the code with a player using the same game version.":"Could not copy the code. Try again.";
    }else if(id==ChallengeLaunch){
        deployChallenge(a,panel.setup);
    }
    a.buttons.clear();
}
static void challengeKey(App& a,int key){
    auto& p=a.sharing;
    if(key==VK_ESCAPE)a.action(ChallengeBack);
    else if(held(VK_CONTROL)&&key=='C')a.action(ChallengeCopy);
    else if(held(VK_CONTROL)&&key=='V')a.action(ChallengePaste);
    else if(key==VK_RETURN)a.action(p.editing?ChallengeSeed:ChallengeLaunch);
    else if(p.editing){
        if(key>=VK_NUMPAD0&&key<=VK_NUMPAD9)key='0'+key-VK_NUMPAD0;
        if(key==VK_BACK){
            if(!p.digits.empty())p.digits.pop_back();
        }else if(key>='0'&&key<='9'&&p.digits.size()<6)p.digits+=char(key);
        else return;
        p.setup.seed=p.digits.empty()?0:std::stoi(p.digits);p.note.clear();
    }
}
