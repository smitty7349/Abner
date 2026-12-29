#include "commander.h"
#include "challenge.h"
#include "learned_style.h"
#include <ctime>
#include <iomanip>
#include <sstream>

namespace riven {
int bitCount(uint64_t m){int n=0;while(m>0){m&=m-1;++n;}return n;}
int calendarDay(){return max(0,int(std::time(nullptr)/86400));}
const Rank& Commander::rank()const{
    const Rank* at=ranks;
    for(const auto& r:ranks)if(level()>=r.level)at=&r;
    return *at;
}
int Commander::points()const{
    int available=level()>=careerCap?careerCap:level()-1;
    for(int n:skills)available-=n;
    return available;
}
bool Commander::adjustSkill(int branch,int delta){
    if(branch<0||branch>=int(skills.size()))return false;
    int& rank=skills[branch];
    int change=clamp(delta,-rank,min(points(),careerSkillLimit-rank));
    rank+=change;
    return change!=0;
}
void Commander::refresh(int day){
    if(day<=today)return;
    today=day;
    std::fill_n(progress.begin(),4,0);
    int week=(day+3)/7;
    if(week>weekly){weekly=week;progress[4]=progress[5]=weekMaps=0;}
}
int Commander::completeExercise(int id){
    if(id<0||id>=exerciseCount)return 0;
    const uint64_t bit=1ull<<id;
    if(academy&bit)return 0;
    academy|=bit;
    const int earned=int(min(id==29?500LL:100LL,serviceLimit-xp));
    xp+=earned;
    return earned;
}
const Dominion* Commander::planetState(int id)const{
    if(world.planet==id)return &world;
    for(const auto& d:other)if(d.planet==id)return &d;
    return nullptr;
}
void Commander::visit(int id){
    for(auto& d:other)if(d.planet==id){std::swap(world,d);return;}
}
bool Commander::choosePath(int n){
    if(!faction||n<0||n>2||!service[faction])return false;
    paths[faction]=n;
    return true;
}
void Commander::deploy(Game& g)const{
    auto& c=g.career;
    c.enabled=true;c.rank=min(level(),careerCap);c.skills=skills;c.paint=paint;c.skin=skin;
    c.faction=faction;c.path=paths[faction];
    auto* home=g.find(0,HQ);
    if(!home)return;
    if(c.rank>=3)g.team[0].metal+=120;
    if(c.rank>=10)home->tier=2;
    if(c.rank>=5){
        V p=home->p;
        auto& eng=g.add(0,Engineer,p+V{4,-3});
        auto place=[&](Kind k,V q){
            if(dist(q,p)<6||!g.checkSite(eng,k,q).empty()||dist(q,eng.p)<4)return false;
            auto& e=g.add(0,k,q);
            e.p=q;e.shore=g.nav.coast(q);e.wet=e.shore<0;
            g.clearGround(e);return true;
        };
        auto site=[&](Kind k){
            for(int radius=7;radius<=24;radius+=2)for(int i=0;i<24;++i){
                float a=i*pi/12;
                if(place(k,p+V{cosf(a),sinf(a)}*float(radius)))return;
            }
        };
        if(c.rank>=15){
            for(auto q:g.seams)if(dist(q,p)<32&&place(Mine,q))break;
            site(Power);
        }
        if(c.rank>=20)site(grants[gift]);
    }
    auto& stock=g.team[0];
    if(skills[Industry]>=5)stock.crystals=min(resourceCap,stock.crystals+3);
    if(skills[Fortification]>=5)g.stocks[0].pulse=min(pulseLimit,g.stocks[0].pulse+3);
    if(skills[Aerospace]>=5)g.add(0,Jet,g.nav.home(0)+V{0,-5});
    if(skills[Maritime]>=5)g.add(0,Boat,g.harbor[0]+V{5,-6});
    if(skills[Logistics]>=5)stock.biomass=min(resourceCap,stock.biomass+4);
    g.economy();g.scan();
}
void Journal::sample(const Game& g,bool force){
    if(!frames.empty()&&!force&&g.ticks-frames.back().ticks<period)return;
    map=int(g.nav.id);mode=int(g.mode);seed=g.nav.seed;colossal=g.nav.colossal;teams=g.teams;eight=g.eight;players=g.players;
    if(!frames.empty()&&g.ticks==frames.back().ticks)frames.pop_back();
    if(frames.size()>=120){
        for(int i=1;i<60;++i)frames[i]=std::move(frames[i*2]);
        frames.resize(60);period=min(200000000,period*2);
    }
    Snapshot f;f.ticks=g.ticks;
    for(int i=0;i<players;++i){
        auto& s=g.team[i];
        f.score[i]=g.mode==MatchMode::Flags?s.captures:g.mode==MatchMode::Hill?s.hillTicks/ticksPerSecond:
            g.mode==MatchMode::Frontier?s.outpostTicks/ticksPerSecond:g.mode==MatchMode::Siege?s.units:int(s.points);
    }
    auto mark=[&](V p,int kind){
        f.marks.push_back((kind<<16)|(clamp(int(p.z*255/g.nav.H),0,255)<<8)|clamp(int(p.x*255/g.nav.W),0,255));
    };
    for(auto& b:g.beacons)mark(b.p,(players>4?9:5)+b.owner);
    for(auto& e:g.all)if(e.up()&&(!e.side||g.seen(e,0))&&f.marks.size()<256)mark(e.p,e.side);
    frames.push_back(std::move(f));
}

static int combatMedals(const Commander& c){
    return (c.flagships>=1?64:0)|(c.veterans>=25?128:0)|(c.salvage>=5000?256:0);
}
Reward Commander::finish(Game& game,Journal journal,int day){
    Reward r;
    if(game.winner<0||game.practice||game.bots[0]||game.ticks<=0)return r;
    refresh(day);
    const auto& c=game.career;
    bool won=game.winner==0;
    auto* hq=game.find(0,HQ);
    r.previous=xp;
    r.base=150+min(150,game.ticks/1200*10)+min(200,c.captured*20+c.built*5)+
        (won?350+100*int(game.difficulty):0);
    if(game.ticks<60*ticksPerSecond)r.base=max(1,r.base*game.ticks/(60*ticksPerSecond));
    const int bit=1<<int(game.nav.id);
    if(won){
        wonMaps|=bit;weekMaps|=bit;
        if(c.elite>=0){elite|=1<<c.elite;r.elite=600;}
    }
    if(c.enabled&&c.faction&&game.ticks>=60*ticksPerSecond)
        service[c.faction]=min(100000000,service[c.faction]+1);
    if(c.province>=0){
        visit(c.planet);
        world.finish(c.province,won,&game);
    }
    int objectives[]={c.captured,c.mines,won&&hq&&!c.recalls,won&&c.naval,won&&game.difficulty==Difficulty::Hard,bitCount(weekMaps)-progress[5]};
    for(int i=0;i<6;++i)if(active(i)&&progress[i]<objectiveGoal[i]){
        progress[i]=min(objectiveGoal[i],progress[i]+objectives[i]);
        if(progress[i]==objectiveGoal[i])r.objectives+=objectiveXP[i];
    }
    // Lifetime totals outlive the ten-result journal and prestige resets.
    // The regular income sample excludes both one-off combat payouts.
    const auto& battle=game.armies[0].combat;
    r.combat=min(1000,battle.xp);
    flagships=min(100000000,flagships+battle.flagships);
    veterans=min(100000000,veterans+battle.veterans);
    salvage=min(100000000,salvage+battle.salvage);
    const int made=min(100000000,int(min(c.income,100000000.f))+game.team[0].recovered()+battle.bounty+battle.salvage);
    metal=min(100000000,metal+made);structures=min(100000000,structures+c.built);
    islands=min(100000000,islands+c.islands);
    army=max(army,c.peak);endurance=max(endurance,game.ticks/ticksPerSecond);earnings=max(earnings,made);
    for(int i=0;i<MeshCount;++i)if(c.made[i]){
        int previous=mastery[i];
        mastery[i]=min(100000000,previous+c.made[i]);
        for(int mark:{10,50,200})if(previous<mark&&mastery[i]>=mark)++r.mastered;
    }
    int old=medals;
    if(metal>=1000000)medals|=1;
    if(structures>=1000)medals|=2;
    if(islands>=100)medals|=4;
    if(won&&hq&&hq->hp<hq->type().hp*.05f&&!hq->reboot)medals|=8;
    if(won&&c.deficit>=1000)medals|=16;
    if(bitCount(wonMaps)==mapCount)medals|=32;
    medals|=combatMedals(*this);
    r.medals=medals^old;
    // A track advances independently, at most once per completed battle.
    // No calendar expiry, missing a day cannot wipe work in progress.
    if(level()>=careerCap&&game.ticks>=60*ticksPerSecond){
        int credit[3][4]={{c.captured,c.islands,c.captured,won&&c.captured>0},
            {c.built,c.mines,c.trained,battle.salvage},
            {battle.kills,battle.veterans,won&&c.naval>0,battle.kills}};
        for(int i=0;i<3;++i){
            int need=tour(i).count-tourProgress[i];
            tourProgress[i]+=clamp(credit[i][ribbons[i]%4],0,need);
            if(tourProgress[i]==tour(i).count){
                tourProgress[i]=0;++ribbons[i];++r.ribbons;
            }
        }
    }
    xp=min(serviceLimit,xp+r.total());
    journal.winner=game.winner;journal.xp=r.total();journal.sample(game,true);
    journal.economy=journal.measured=game.completeRecords;
    journal.firstRival=c.enabled?c.rival:0;
    journal.armies=game.armies;journal.uplinks=game.orbit.won;
    if(journal.measured&&journal.teams)journal.playerTraining=game.playerTraining;
    history.push_front(std::move(journal));if(history.size()>10)history.pop_back();
    return r;
}

void Journal::write(std::ostream& out)const{
    out<<map<<' '<<mode<<' '<<seed<<' '<<players<<' '<<winner<<' '<<xp<<' '<<period<<' '<<frames.size()<<'\n';
    for(auto& f:frames){
        out<<f.ticks;
        for(int s=0;s<max(4,players);++s)out<<' '<<f.score[s];
        out<<' '<<f.marks.size();
        for(int n:f.marks)out<<' '<<n;
        out<<'\n';
    }
}
bool Journal::read(std::istream& in){
    int count;
    if(!(in>>map>>mode>>seed>>players>>winner>>xp>>period>>count)||map<0||map>=mapCount||mode<0||mode>5||
        seed<0||seed>999999||players<2||(players>4&&players!=8)||winner<0||winner>max(4,players)||xp<0||xp>100000||
        period<200||period>200000000||count<1||count>120)return false;
    frames.clear();
    for(int i=0;i<count;++i){
        Snapshot f;int size;
        if(!(in>>f.ticks)||f.ticks<0||f.ticks>1000000000||(i&&f.ticks<=frames.back().ticks))return false;
        for(int j=0;j<max(4,players);++j)if(!(in>>f.score[j])||f.score[j]< -100000000||f.score[j]>100000000)return false;
        if(!(in>>size)||size<0||size>256)return false;
        f.marks.resize(size);
        for(int& n:f.marks)if(!(in>>n)||n<0||n>=((players>4?17:9)<<16))return false;
        frames.push_back(std::move(f));
    }
    return true;
}
// A running checkpoint uses just the original timeline. Results add the
// per-side ledger only after play ends, including previously unseen units.
static bool specialistHistory(const Journal& j){
    return j.measured&&std::any_of(j.armies.begin(),j.armies.end(),[](auto& a){return a.includesSpecialists();});
}
void Journal::writeArmy(std::ostream& out)const{
    // Codes 1 and 2 remain valid inside new careers. A missing economy
    // on an older battle is distinct from a measured zero.
    const bool wide=economy||specialistHistory(*this);
    out<<(!measured?0:economy?3:wide?2:1)<<'\n';
    if(!measured)return;
    out<<firstRival<<'\n';
    for(int side=0;side<players;++side){
        const auto& s=armies[side];
        out<<s.landings<<' '<<uplinks[side];
        for(int i=0;i<(wide?MeshCount:Vanguard);++i)if(trainedUnit(Kind(i)))
            out<<' '<<s.trained[i]<<' '<<s.lost[i]<<' '<<s.defeats[i]<<' '<<s.captures[i];
        if(economy){
            const auto& b=s.combat;
            out<<' '<<b.kills<<' '<<b.destroyedValue<<' '<<b.bounty<<' '<<b.salvage<<' '<<b.xp
               <<' '<<b.flagships<<' '<<b.veterans<<' '<<b.upgraded<<' '<<int(b.partial);
        }
        out<<'\n';
    }
}
bool Journal::readArmy(std::istream& in,bool allowEconomy){
    auto count=[&](int& n){return bool(in>>n)&&n>=0&&n<=100000000;};
    int available;
    if(!count(available)||available>(allowEconomy?3:2))return false;
    economy=available==3;
    measured=available!=0;
    if(!measured)return true;
    if(!count(firstRival)||firstRival>Orin)return false;
    for(int side=0;side<players;++side){
        auto& s=armies[side];
        if(!count(s.landings)||!count(uplinks[side]))return false;
        for(int i=0;i<(available==1?Vanguard:MeshCount);++i)if(trainedUnit(Kind(i)))
            if(!count(s.trained[i])||!count(s.lost[i])||!count(s.defeats[i])||!count(s.captures[i]))return false;
        if(economy){
            auto& b=s.combat;
            if(!(in>>b.kills>>b.destroyedValue>>b.bounty>>b.salvage>>b.xp
                   >>b.flagships>>b.veterans>>b.upgraded>>b.partial)||!b.valid())return false;
        }
    }
    return true;
}
void Commander::write(std::ostream& out)const{
    bool personal=std::any_of(history.begin(),history.end(),[](const Journal& j){
        return j.teams&&j.measured&&j.playerTraining!=std::array<int,MeshCount>{};
    });
    bool coded=std::any_of(history.begin(),history.end(),[](const Journal& j){return !j.challengeCode.empty();});
    bool command=personal||coded||paint>=6||prestige||xp>100000000||serviceTitle||ribbons!=std::array<int,3>{}||
        tourProgress!=std::array<int,3>{}||retired[0]!=0||academy>=(1ull<<42)||elite>=(1<<10);
    bool giant=command||std::any_of(history.begin(),history.end(),[](const Journal& j){return j.colossal||j.teams;});
    bool combat=giant||flagships||veterans||salvage||medals>63||
        std::any_of(history.begin(),history.end(),[](const Journal& j){return j.economy;});
    bool expanded=std::any_of(skills.begin(),skills.end(),[](int n){return n>3;});
    bool specialists=academy>=1ull<<30||std::any_of(mastery.begin()+Vanguard,mastery.end(),[](int n){return n!=0;});
    auto veteranRecord=[](const Dominion& d){
        return std::any_of(d.veterans.begin(),d.veterans.end(),[](auto& v){
            return v.kind>=Vanguard||v.merit>9||v.callSign;
        });
    };
    specialists|=veteranRecord(world)||std::any_of(other.begin(),other.end(),veteranRecord)||
                 std::any_of(history.begin(),history.end(),specialistHistory);
    bool extended=combat||specialists||expanded||academy||faction||world.planet||world.turns;
    for(int n:service)extended|=n>0;
    for(auto& d:other)extended|=d.turns>0;
    const int version=personal?11:coded?10:command?9:giant?8:combat?7:specialists?6:expanded?5:academy?4:extended?3:2;
    out<<"ABNER_CAREER "<<version<<' '<<lastCheckpoint<<'\n';
    if(version>=9){for(auto id:retired)out<<id<<' ';out<<'\n';}
    if(version>=4)out<<academy<<'\n';
    if(version>=9){
        out<<serviceTitle;
        for(int i=0;i<3;++i)out<<' '<<ribbons[i]<<' '<<tourProgress[i];
        out<<'\n';
    }
    out<<xp<<' ';
    for(int n:{prestige,paint,skin,gift,medals,title,elite,metal,structures,islands,wonMaps,army,endurance,earnings,today,weekly,weekMaps})out<<n<<' ';
    if(version>=7)out<<flagships<<' '<<veterans<<' '<<salvage<<' ';
    for(int n:progress)out<<n<<' ';
    for(int n:skills)out<<n<<' ';
    for(int i=0;i<(version>=6?MeshCount:Vanguard);++i)out<<mastery[i]<<' ';
    out<<'\n';world.write(out);
    if(extended){
        out<<faction;
        for(int i=1;i<=factionCount;++i)out<<' '<<service[i]<<' '<<paths[i];
        out<<'\n';
        for(auto& d:other)d.write(out);
    }
    out<<'\n'<<history.size()<<'\n';
    for(auto& j:history){
        j.write(out);
        if(giant)out<<j.colossal<<' '<<j.teams<<' '<<j.eight<<'\n';
        j.writeArmy(out);
        if(version>=10)out<<(j.challengeCode.empty()?"-":j.challengeCode)<<'\n';
        // Keep the shared Fronts ledger unchanged. Older team entries in
        // this career have zero personal counts and do not teach the AI.
        if(version>=11&&j.teams&&j.measured){
            const auto& trained=j.playerTraining;
            out<<std::count_if(trained.begin(),trained.end(),[](int n){return n!=0;});
            for(int i=0;i<MeshCount;++i)if(trained[i])out<<' '<<i<<' '<<trained[i];
            out<<'\n';
        }
    }
}
bool Commander::read(std::istream& in){
    Commander c;
    string magic;int ver,count;
    if(!(in>>std::setw(20)>>magic>>ver>>c.lastCheckpoint)||magic!="ABNER_CAREER"||ver<1||ver>11||c.lastCheckpoint<0)return false;
    if(ver>=9)for(auto& id:c.retired)if(!(in>>id)||id<0)return false;
    auto take=[&](int& n,int limit=100000000){return bool(in>>n)&&n>=0&&n<=limit;};
    if(ver>=4&&(!(in>>c.academy)||c.academy>=(1ull<<(ver>=9?exerciseCount:ver>=6?42:30))||(ver==4&&!c.academy)))return false;
    if(ver>=9){
        if(!take(c.serviceTitle,3))return false;
        for(int i=0;i<3;++i)if(!take(c.ribbons[i],2000000000)||!take(c.tourProgress[i],c.tour(i).count-1))return false;
        if(c.serviceTitle&&!c.ribbons[c.serviceTitle-1])return false;
    }
    if(!(in>>c.xp)||c.xp<0||c.xp>(ver>=9?serviceLimit:100000000LL)||!take(c.prestige,999)||!take(c.paint,ver>=9?paintCount-1:5)||!take(c.skin,3)||!take(c.gift,4)||
       !take(c.medals,ver>=7?(1<<medalCount)-1:63)||!take(c.title,ver>=7?medalCount:6)||
       !take(c.elite,(1<<(ver>=9?operationCount:10))-1)||!take(c.metal)||!take(c.structures)||
       !take(c.islands)||!take(c.wonMaps,(1<<mapCount)-1)||!take(c.army)||!take(c.endurance)||
       !take(c.earnings)||!take(c.today)||!take(c.weekly)||!take(c.weekMaps,(1<<mapCount)-1))return false;
    // A legacy reset spent at least 49,000 XP. Version 9 stores the
    // restored total so loading the same save never adds it twice.
    if(ver<9)c.xp+=1LL*c.prestige*(careerCap-1)*levelCost;
    if(c.paint>=6&&c.paint>=c.colors())return false;
    if(c.level()<careerCap&&(c.ribbons!=std::array<int,3>{}||c.tourProgress!=std::array<int,3>{}||c.prestige))return false;
    if(c.title&&!(c.medals&(1<<(c.title-1))))return false;
    if(ver>=7&&(!take(c.flagships)||!take(c.veterans)||!take(c.salvage)||(c.medals&~63)!=combatMedals(c)))return false;
    for(int i=0;i<6;++i)if(!take(c.progress[i],objectiveGoal[i]))return false;
    if(c.progress[5]!=min(5,bitCount(c.weekMaps)))return false;
    for(auto& n:c.skills)if(!take(n,ver>=5?careerSkillLimit:3))return false;
    for(int i=0;i<(ver>=6?MeshCount:Vanguard);++i)if(!take(c.mastery[i]))return false;
    if(c.points()<0||!c.world.read(in))return false;
    if(ver>=3){
        if(!take(c.faction,factionCount))return false;
        for(int i=1;i<=factionCount;++i)
            if(!take(c.service[i])||!take(c.paths[i],2)||(!c.service[i]&&c.paths[i]))return false;
        for(auto& d:c.other)if(!d.read(in))return false;
        for(int i=0;i<planetCount;++i)if(!c.planetState(i))return false;
    }else if(c.world.planet)return false;
    if(!take(count,10))return false;
    c.history.resize(count);
    for(auto& j:c.history){
        if(!j.read(in))return false;
        if(ver>=8&&!(in>>j.colossal>>j.teams>>j.eight))return false;
        if((j.colossal||j.teams)&&!battlefields[j.map].frontier)return false;
        if(j.eight){
            if(!j.colossal||(j.teams?(j.players!=2&&j.players!=4):j.players!=8))return false;
        }else if(j.players>4||(j.teams&&j.players!=2))return false;
        if(ver>=2&&!j.readArmy(in,ver>=7))return false;
        if(ver>=10){
            string code;
            if(!(in>>std::setw(Challenge::maxLength+1)>>code))return false;
            if(code!="-"){
                Challenge setup;
                if(!Challenge::decode(code,setup)||!setup.matches(j))return false;
                j.challengeCode=code;
            }
        }
        if(ver>=11&&j.teams&&j.measured){
            int entries,previous=-1;
            if(!take(entries,MeshCount))return false;
            for(int i=0;i<entries;++i){
                int k;
                if(!take(k,MeshCount-1)||k<=previous||!trainedUnit(Kind(k))||
                   !take(j.playerTraining[k],j.armies[0].trained[k])||!j.playerTraining[k])return false;
                previous=k;
            }
        }
    }
    in>>std::ws;
    if(!in.eof()||in.bad())return false;
    *this=std::move(c);return true;
}
}
