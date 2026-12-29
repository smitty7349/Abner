void challengeCard(){
    auto& p=a.sharing;
    auto& setup=p.setup;
    auto& rules=setup.rules;
    float w=a.v.w,h=a.v.h,x=w/2-390,y=h/2-257,l=x+34;
    box({0,0,w,h},deep,.83f);box({x,y,780,514},panel);
    box({x,y,780,3},ice);
    text(l,y+35,"S K I R M I S H     /     C H A L L E N G E     0 1",13,ice,2);
    text(l,y+80,string(battlefields[setup.map].name)+(setup.giant?"   /   Colossal":""),31,white,3,490);
    string digits=p.editing&&!p.digits.empty()?p.digits:std::to_string(setup.seed);
    btn({l+515,y+54,195,48},ChallengeSeed,"Seed    "+digits+(p.editing?"_":""),
        "Click, type up to six digits, then press Enter.",p.editing,16);
    text(l,y+126,string(modeName(MatchMode(setup.mode)))+"    /    "+lineupLabel(setup.lineup)+
         "    /    "+levelName(Difficulty(setup.difficulty))+" AI    /    "+(setup.fixed?"Fixed HQ":"Walking HQ"),18,white,2,710);
    auto n=[](int value){return std::to_string(value);};
    auto mode=MatchMode(setup.mode);
    string goal=rules.minutes?n(rules.minutes)+" min":"Untimed";
    if(rules.points)goal+="    /    "+string(ruleField(mode,rules,ScoreRule).title)+" "+n(rules.points)+(mode==MatchMode::Hill?" s":"");
    if(mode==MatchMode::Frontier)goal+="    /    "+n(rules.outposts)+" outposts";
    if(vulnerableHQ(mode))goal+="    /    HQ recovery "+n(rules.recovery)+" min";
    text(l,y+158,goal,16,muted,1,710);
    text(l,y+186,n(rules.metal)+" metal    /    "+n(rules.pace)+"% pace    /    Light "+lightPresetNames[setup.light]+
        "    /    Weather "+skyPresetNames[setup.sky]+(setup.convoy?"    /    Repair convoy":""),16,muted,1,710);
    text(l,y+237,"SHARE CODE",13,gold,2);
    text(l,y+237,"Manual opening    /    No career bonuses",14,muted,1,710,2);
    box({l,y+257,710,55},deep);
    center({w/2,y+284},setup.encode(),17,ice,4,694);
    btn({l,y+327,350,44},ChallengeCopy,"Copy code     Ctrl+C");
    btn({l+360,y+327,350,44},ChallengePaste,"Paste code     Ctrl+V");
    string note=p.editing?"Enter up to six digits, then press Enter. Zero restores the original map.":
        "Edit the seed or paste a code. Your saved opening and rules stay unchanged.";
    center({w/2,y+402},p.note.empty()?note:p.note,16,p.note.empty()?muted:gold,1,713);
    btn({l,y+435,210,49},ChallengeBack,"Back     Esc");
    btn({l+220,y+435,490,49},ChallengeLaunch,"Deploy challenge","Start a new skirmish",true,17);
}
