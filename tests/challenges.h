#pragma once
#include "challenge.h"

static void checkChallenges(){
    Challenge c,parsed;
    assert(Challenge::decode("AB3-1-4-4123-5-6-1-1-1-4-4-1-40-0-0-1200-100-20-70",parsed));
    assert(parsed.seed==4123&&parsed.lineup==6&&parsed.map==int(MapId::Delta)&&parsed.convoy);
    for(int map=0;map<mapCount;++map){
        c.map=map;c.seed=999999;
        c.mode=battlefields[map].frontier?int(MatchMode::Frontier):map%5;
        c.rules=defaultMatches()[c.mode];
        assert(Challenge::decode(c.encode(),parsed)&&parsed.encode()==c.encode());
    }
    c.map=int(MapId::Delta);c.mode=int(MatchMode::Frontier);c.rules=colossalDefaults;
    c.lineup=5;c.giant=1;c.convoy=1;c.fixed=1;c.difficulty=2;c.sky=2;c.light=3;
    c.rules.points=90000;c.rules.metal=1312;
    string code=c.encode();
    assert(Challenge::decode(code,parsed)&&parsed.rules.points==90000&&parsed.convoy&&parsed.lineup==5);
    for(auto bad:{code+"-",code.substr(0,code.size()-1),"AB3-2"+code.substr(5),string(1000,'0'),
                  "AB3-1-999999999999"+code.substr(7),code.substr(0,8)+"1"+code.substr(9)})
        assert(!Challenge::decode(bad,parsed)&&parsed.encode()==code);
    c.giant=0;assert(!c.valid());c.giant=1;
    c.rules.outposts=15;assert(!c.valid());c.rules.outposts=20;
    c.rules.minutes=999999;assert(!c.valid());c.rules.minutes=40;
    c.map=0;assert(!c.valid());

    Journal j;j.map=parsed.map;j.seed=parsed.seed;j.mode=parsed.mode;
    j.players=4;j.colossal=j.teams=j.eight=true;
    for(int i=0;i<4;i++){
        Snapshot f;f.ticks=i*200;f.score[0]=10*i;f.score[3]=i>=2?35:0;
        f.marks={(i?5:4)<<16};j.frames.push_back(f);
    }
    auto events=turningPoints(j);
    assert(events.size()==3&&events[0].label=="Took A"&&events[0].frame==1);
    assert(events[1].label=="Lost lead"&&events[1].frame==2&&events[2].label=="Finish");
    assert(Challenge::standard(j).lineup==5&&parsed.matches(j));
    Commander saved,copy;
    saved.history.push_back(j);
    j.challengeCode=code;saved.history.push_front(j);
    std::stringstream stream;saved.write(stream);
    assert(stream.str().find("ABNER_CAREER 10 ")==0&&copy.read(stream));
    assert(copy.history.front().challengeCode==code&&copy.history.back().challengeCode.empty());
    parsed.seed=5;
    string bad=stream.str();bad.replace(bad.find(code),code.size(),parsed.encode());
    std::istringstream mismatch(bad);
    assert(!copy.read(mismatch)&&copy.history.front().challengeCode==code);
    std::cout<<"Challenge generations, validation, legacy history and timeline jumps passed\n";
}
