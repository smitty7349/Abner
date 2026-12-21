#pragma once
#include "commander.h"

namespace riven {
// Public starting conditions only. Keep version 1 field order stable.
struct Challenge {
    int map=0,seed=0,mode=0,lineup=0,giant=0,fixed=0,difficulty=1,sky=cycling,light=cycling,convoy=0;
    MatchRules rules=defaultMatches()[0];
    static constexpr int maxLength=96;

    bool valid()const{
        if(map<0||map>=mapCount||mode<0||mode>int(MatchMode::Frontier)||seed<0||seed>999999)return false;
        const bool frontier=battlefields[map].frontier;
        return frontier==(mode==int(MatchMode::Frontier))&&giant>=0&&giant<=int(frontier)&&
            lineup>=0&&lineup<=(giant?6:frontier?3:0)&&fixed>=0&&fixed<=1&&difficulty>=0&&difficulty<=2&&
            sky>=0&&sky<=cycling&&light>=0&&light<=cycling&&convoy>=0&&convoy<=giant&&
            validRules(MatchMode(mode),rules);
    }
    string encode()const{
        if(!valid())return {};
        string code="AB3-1";
        for(int n:{map,seed,mode,lineup,giant,fixed,difficulty,sky,light,convoy,
                   rules.minutes,rules.points,rules.recovery,rules.metal,rules.pace,rules.outposts})
            code+="-"+std::to_string(n);
        int check=0;
        for(char ch:code)check=(check*31+ch)%97;
        return code+"-"+std::to_string(check);
    }
    static bool decode(const string& code,Challenge& out){
        if(code.size()>maxLength||code.compare(0,6,"AB3-1-")!=0)return false;
        Challenge c;
        size_t pos=6;
        for(int* field:{&c.map,&c.seed,&c.mode,&c.lineup,&c.giant,&c.fixed,&c.difficulty,&c.sky,&c.light,
                        &c.convoy,&c.rules.minutes,&c.rules.points,&c.rules.recovery,&c.rules.metal,&c.rules.pace,&c.rules.outposts}){
            size_t start=pos;
            *field=0;
            while(pos<code.size()&&code[pos]>='0'&&code[pos]<='9'){
                if(pos-start>=6)return false;
                *field=*field*10+(code[pos++]-'0');
            }
            if(pos==start||pos>=code.size()||code[pos++]!='-')return false;
        }
        if(c.encode()!=code)return false;
        out=c;return true;
    }
    static Challenge from(const Game& g){
        return {int(g.nav.id),g.nav.seed,int(g.mode),g.lineup(),g.nav.colossal,g.stationary,
            int(g.difficulty),g.career.weatherMode(),g.career.lightMode,g.convoy.enabled,g.rules};
    }
    static Challenge standard(const Journal& j){
        Challenge c;
        c.map=j.map;c.seed=j.seed;c.giant=j.colossal;
        if(battlefields[j.map].frontier){
            c.mode=int(MatchMode::Frontier);
            c.lineup=j.eight?(j.teams?(j.players==2?4:5):6):j.teams?3:j.players-2;
        }else if(j.mode<int(MatchMode::Frontier))c.mode=j.mode;
        c.rules=c.giant?colossalDefaults:defaultMatches()[c.mode];
        return c;
    }
    bool matches(const Journal& j)const{
        return map==j.map&&seed==j.seed&&mode==j.mode&&giant==int(j.colossal)&&lineup==standard(j).lineup;
    }
};

struct ChallengePanel {
    bool open=false,editing=false,active=false;
    Challenge setup;
    string note,digits;
};

struct TurningPoint {int frame;string label;};
// Only compare data already visible in the journal. Compression preserves
// order, but the sample time can be later than the actual change of hands.
inline vector<TurningPoint> turningPoints(const Journal& j){
    vector<TurningPoint> result;
    if(j.frames.empty())return result;
    auto gap=[&](const Snapshot& s){
        return s.score[0]-*std::max_element(s.score.begin()+1,s.score.begin()+j.players);
    };
    int prev=gap(j.frames.front()),lastLead=prev;
    int swing=0,shift=0,flip=0;
    int owner=max(4,j.players)+1;
    for(int i=1;i<int(j.frames.size());++i){
        auto& a=j.frames[i-1];auto& b=j.frames[i];
        int now=gap(b);
        if(now&&lastLead&&(now>0)!=(lastLead>0))flip=i;
        if(now)lastLead=now;
        if(std::abs(now-prev)>std::abs(shift)){swing=i;shift=now-prev;}
        prev=now;
        if(result.empty())for(size_t n=0;n<min(a.marks.size(),b.marks.size());++n){
            int before=a.marks[n]>>16,after=b.marks[n]>>16;
            if(min(before,after)<owner-1||n>=maxOutposts)break;
            if((before==owner)!=(after==owner)){
                result.push_back({i,string(after==owner?"Took ":"Lost ")+char('A'+n)});break;
            }
        }
    }
    auto add=[&](int frame,const string& label){
        if(result.size()<3&&std::none_of(result.begin(),result.end(),[&](auto& p){return p.frame==frame;}))
            result.push_back({frame,label});
    };
    if(flip)add(flip,lastLead>0?"Took lead":"Lost lead");
    if(swing)add(swing,string("Gap ")+(shift>0?"+":"")+std::to_string(shift));
    add(int(j.frames.size())-1,"Finish");
    std::sort(result.begin(),result.end(),[](auto& a,auto& b){return a.frame<b.frame;});
    return result;
}
}
