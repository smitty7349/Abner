// The Academy uses the real game simulation. Only graduation turns on the full economy AI.
static_assert(Academy::count==Commander::exerciseCount&&Academy::count==AcademyEnd-AcademyPick);
void App::startExercise(){
    school.phase=Academy::Briefing;
    menu=true;fromTitle=true;
    game.nav.load(MapId::Sound,0);game.stationary=true;
    game.difficulty=Difficulty::Easy;game.bots[0]=game.bots[1]=false;
    reset(school.id()==29?MatchMode::Blitz:MatchMode::Classic,true);
    school.setup(game);
    menu=false;
    r.bake(game);r.bakeMap(v.area);buttons.clear();
    auto* lead=game.get(school.drill.player);
    selected={lead->id};v.intro=true;
    // Present the actual selected model to the right of the briefing.
    v.yaw=.56f;v.tilt=-.11f;v.span=max(15.f,lead->type().size*6.f);
    v.adjust();
    float surface=game.nav.height(lead->p)+airY(lead->k)+lead->type().size*.54f;
    v.center=lead->p-v.right*(v.span*.19f)-perp(v.right)*(surface*v.up/v.pitch);
    restCamera();
}
void App::focusExercise(){
    auto& d=school.drill;
    auto* lead=game.get(d.player);
    if(!lead)return;
    if(school.id()==0&&game.find(0,Engineer))lead=game.find(0,Engineer);
    if(school.id()==24&&game.find(0,Factory))lead=game.find(0,Factory);
    if(school.id()==25&&game.team[0].hqTier>=2)lead=game.get(d.ally);
    if(school.id()==42)lead=game.get(d.ally); // Fly the scout while Skyfall watches the coast.
    if(!lead)return;
    selected={lead->id};
    if(school.id()==26)selected={d.player,d.ally,d.extra};
    idleOpen=build=placingPass=false;ghost=-1;quickTrain=0;planner={};strikePick=StrikePick::Closed;
    v.yaw=v.tilt=0;v.intro=false;v.targetSpan=0;
    V a=lead->p,b=d.target;
    if(school.id()==42||school.id()==19)b=game.get(d.enemy)?game.get(d.enemy)->p:d.target;
    float wide=fabsf(b.x-a.x),high=fabsf(b.z-a.z);
    v.span=max(44.f,max(wide*1.9f,(high+14)*.72f*v.w/v.playHeight()));
    if(school.id()==28)v.span=88;
    if(transport(lead->k))v.span=max(v.span,wide*2.6f);
    if(school.id()==29)v.span=48;
    v.center=(a+b)*.5f;v.adjust();restCamera();
}
void App::schoolAction(int id){
    if(id==AcademyOpen){
        if(!menu||page!=FrontPage::Title)return;
        beforeSchool={game.nav.id,game.mode,game.difficulty,game.players,game.stationary,game.nav.colossal,game.teams,game.eight};schoolSeed=game.nav.seed;
        previousBot[0]=game.bots[0];previousBot[1]=game.bots[1];
        savedCrewSize=crewSize;savedNearest=nearestPosts;savedAppend=crewAppend;
        school={};school.phase=Academy::Directory;
        for(int i=0;i<school.count;++i)if(!(commander().academy&(1ULL<<syllabus[i]))){school.cursor=i;break;}
    }
    if(!school.active())return;
    drag=None;keysOn=false;buttons.clear();
    if(id==AcademyList||id==AcademyExit){
        if(!menu){
            menu=true;game.nav.load(beforeSchool.map,schoolSeed,beforeSchool.colossal);
            game.players=beforeSchool.players;game.teams=beforeSchool.teams;game.eight=beforeSchool.eight;game.difficulty=beforeSchool.difficulty;
            game.stationary=beforeSchool.stationary;game.bots[0]=previousBot[0];game.bots[1]=previousBot[1];
            reset(beforeSchool.mode);r.bake(game);r.bakeMap(v.area);
        }
        school.phase=id==AcademyList?Academy::Directory:Academy::Closed;
        crewSize=savedCrewSize;nearestPosts=savedNearest;crewAppend=savedAppend;
        page=FrontPage::Title;fromTitle=false;restCamera();return;
    }
    if(id>=AcademyChapter&&id<AcademyChapter+school.chapters){
        int ch=id-AcademyChapter;school.cursor=courses[ch].start;
        for(int i=school.cursor;i<school.limit(ch);++i)
            if(!(commander().academy&(1ULL<<syllabus[i]))){school.cursor=i;break;}
    }
    if(id>=AcademyPick&&id<AcademyEnd)school.cursor=id-AcademyPick;
    if(id==AcademyStart||id==AcademyRetry)startExercise();
    if(id==AcademyNext){
        if(school.cursor+1>=school.count){schoolAction(AcademyList);return;}
        ++school.cursor;startExercise();
    }
    if(id==AcademyRun){
        school.phase=Academy::Live;paused=false;focusExercise();audio(Soundtrack::Deploy);
    }
    if(id==AcademyFocus)focusExercise();
}
bool App::schoolKey(int code){
    if(!school.active())return false;
    if(!school.modal()){
        if(code=='O'&&!held(VK_CONTROL))return true;
        if(!paused&&!help&&code==VK_BACK&&held(VK_CONTROL)){schoolAction(AcademyRetry);return true;}
        return false;
    }
    bool choose=school.phase==Academy::Directory;
    if(code==VK_ESCAPE)schoolAction(choose?AcademyExit:AcademyList);
    else if(code==VK_RETURN||code==VK_SPACE)schoolAction(choose?AcademyStart:school.phase==Academy::Briefing?
        AcademyRun:school.phase==Academy::Lost?AcademyRetry:AcademyNext);
    else if(choose){
        if(code==VK_UP||code==VK_DOWN)schoolAction(AcademyChapter+(school.chapter()+school.chapters+(code==VK_DOWN?1:-1))%school.chapters);
        if(code==VK_LEFT||code==VK_RIGHT||code==VK_TAB)schoolAction(AcademyPick+(school.cursor+school.count+(code==VK_LEFT?-1:1))%school.count);
        if(code>='0'&&code<='9')schoolAction(AcademyChapter+(code=='0'?9:code-'1'));
    }else if(code=='R')schoolAction(AcademyRetry);
    return true;
}
void App::updateExercise(){
    int outcome=school.result(game,groups[1]);
    if(!outcome)return;
    school.phase=outcome==1?Academy::Won:Academy::Lost;
    if(outcome==1){
        school.xp=commander().completeExercise(school.id());
        storeCareer();
    }
    paused=false;keysOn=objectiveKey=regiments=worksOpen=spacePanel.open=false;
    crewPanel=help=options=false;planner={};drag=None;buttons.clear();
    acc=0;audio(outcome>0?Soundtrack::Objective:Soundtrack::Defeat);
}
