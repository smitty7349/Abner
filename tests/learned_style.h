#pragma once
#include "../src/commander.h"
#include "../src/challenge.h"

static void checkLearnedStyle(){
    using namespace riven;
    Commander player;
    Profiles profiles;
    auto& shared=profiles.current();
    auto style=[&](MatchMode mode=MatchMode::Classic){return learnStyle(profiles.plan(mode),player,mode);};
    assert(!style().personalized()&&style().samples==0);

    // Learn is independent of auto-start. Prefer the representative example
    // over an outlier, and never copy a different profile or mode's plan.
    shared.remember=true;
    vector<Kind> usual{Engineer,Mine,Power,Mine,Field};
    assert(learnOpening(shared,usual)&&learnOpening(shared,{Engineer,Factory})&&learnOpening(shared,usual));
    assert(!shared.autoStart&&!shared.useLearned&&style().opening==usual);
    profiles.customize(MatchMode::Frontier,true);
    auto& front=profiles.plan(MatchMode::Frontier);
    front.steps={Engineer,Yard,Power};front.useSteps=true;
    front.habits.additions={Power,Power,Field};
    front.habits.production={Jet,Jet,Gunship};front.habits.upgrades={{Factory,2},{Factory,2},{Core,3}};front.habits.stance=1;front.habits.rally=2;
    auto custom=style(MatchMode::Frontier);
    vector<Kind> expected{Engineer,Yard,Power,Power,Field};
    assert(custom.opening==expected&&custom.stance==1&&custom.rally==2);
    assert(custom.upgrades.size()==2&&custom.upgrades.front().kind==Factory&&custom.upgrades.back().tier==3);
    assert(custom.preference[Jet]==100&&custom.preference[Gunship]==50);
    assert(style().opening==usual&&style().preference[Jet]==0);
    front.useHabits=false;
    auto disabled=style(MatchMode::Frontier);
    assert(disabled.opening==front.steps&&disabled.stance==-1&&!disabled.rally&&!disabled.preference[Jet]);
    profiles.active=1;
    assert(!style().personalized());
    profiles.active=0;
    shared={};shared.reactors=50;shared.engineers=6;shared.extractors=16;
    shared.habits.additions={Factory,Factory,Yard};
    auto capped=style().opening;
    assert(std::count(capped.begin(),capped.end(),Engineer)==4);
    assert(std::count(capped.begin(),capped.end(),Mine)==5);
    assert(std::count(capped.begin(),capped.end(),Power)==4);
    assert(std::count(capped.begin(),capped.end(),Factory)==1&&capped.back()==Yard&&capped.size()<=24);

    shared={};
    auto sample=[](Kind unit,int n){
        Journal j;j.measured=true;j.armies[0].trained[unit]=n;return j;
    };
    auto allied=sample(Bomber,100);allied.teams=true;
    auto partial=sample(Boat,100);partial.armies[0].combat.partial=true;
    auto old=sample(Cruiser,100);old.measured=false;
    auto other=sample(Engineer,10);other.armies[1].trained[Jet]=4;
    player.history={allied,partial,old,other};
    assert(!style().personalized()&&!style().samples);
    auto current=sample(Tank,6);
    auto previous=sample(Raider,100000000);previous.mode=int(MatchMode::Frontier);
    player.history.push_front(previous);player.history.push_front(current);
    auto classic=style();
    assert(classic.samples==2&&classic.preference[Tank]==100&&classic.preference[Raider]>0&&classic.preference[Raider]<100);
    assert(!classic.preference[Bomber]&&!classic.preference[Cruiser]&&!classic.preference[Engineer]);
    assert(!classic.preference[Jet]&&!classic.preference[Boat]);
    assert(style(MatchMode::Frontier).preference[Raider]==100);
    player.history[1].mode=int(MatchMode::Classic);
    assert(style().preference[Tank]>style().preference[Raider]);
    assert(player.history[1].armies[0].trained[Raider]==100000000);
    {
        Game game;
        game.nav.load(MapId::Starfall);game.lineup(3);game.reset(MatchMode::Frontier);
        game.ticks=1200;game.winner=1;
        game.armies[0].trained[Raider]=99;
        game.armies[0].trained[Tank]=5;
        Commander team,restored;
        auto save=[](const Commander& c){std::ostringstream out;c.write(out);return out.str();};
        auto load=[&](const string& image){std::istringstream in(image);return restored.read(in);};
        assert(team.finish(game,{},20000).total()>0&&team.history.front().teams);
        auto legacy=save(team);
        assert(legacy.find("ABNER_CAREER 8 ")==0&&load(legacy)&&save(restored)==legacy);
        assert(!learnStyle(shared,restored,MatchMode::Frontier).personalized());
        game.playerTraining[Tank]=4;
        assert(team.finish(game,{},20001).total()>0);
        auto& battle=team.history.front();
        battle.challengeCode=Challenge::standard(battle).encode();
        auto image=save(team);
        assert(image.find("ABNER_CAREER 11 ")==0&&load(image)&&save(restored)==image);
        auto result=learnStyle(shared,restored,MatchMode::Frontier);
        assert(result.samples==1&&result.preference[Tank]==100&&!result.preference[Raider]);
        assert(restored.history.front().armies[0].trained[Raider]==99);
        auto start=image.find(battle.challengeCode+"\n");
        assert(start!=string::npos);
        start+=battle.challengeCode.size()+1;
        auto end=image.find('\n',start);
        assert(end!=string::npos);
        string tank=std::to_string(int(Tank));
        for(string wrong:{"1 "+tank+" 6","2 "+tank+" 2 "+tank+" 2","1 "+std::to_string(int(HQ))+" 1"}){
            assert(!load(image.substr(0,start)+wrong+image.substr(end))&&save(restored)==image);
        }
    }
    std::cout<<"Local player style, openings, mode weighting and isolation passed\n";
}
