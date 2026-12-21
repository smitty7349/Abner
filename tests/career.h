#include "commander.h"
static void checkCareerSkills(){
    Commander c;
    assert(!c.adjustSkill(Industry,1)&&!c.adjustSkill(-1,5)&&!c.adjustSkill(5,5));
    c.xp=3000;assert(c.adjustSkill(Industry,5)&&c.skills[Industry]==3&&!c.points());
    assert(c.adjustSkill(Industry,-5)&&c.points()==3&&!c.skills[Industry]);
    c.xp=48000;c.skills.fill(3);
    assert(c.points()==33);
    auto save=[](const Commander& p){std::ostringstream out;p.write(out);return out.str();};
    auto restore=[&](const string& data){std::istringstream in(data);return c.read(in);};
    auto legacy=save(c);
    assert(legacy.find("ABNER_CAREER 2 ")==0&&restore(legacy)&&save(c)==legacy);
    assert(c.skills[Fortification]==3&&c.points()==33);
    // Old saves include just the XP earned since the last Prestige.
    auto reset=legacy;reset.replace(reset.find("48000 0 "),8,"3000 2 ");
    assert(restore(reset)&&c.level()==102&&c.xp==101000&&c.stars()==10);
    assert(restore(save(c))&&c.xp==101000&&c.points()==35);
    assert(restore(legacy));
    c.xp=49000;assert(c.points()==35);
    for(int i=0;i<5;++i){
        assert(c.adjustSkill(i,5)&&c.adjustSkill(i,5)&&c.skills[i]==10&&!c.adjustSkill(i,1));
    }
    assert(!c.points());
    {
        Commander vet=c;
        assert(vet.colors()==6);
        vet.xp=59693;assert(vet.level()==60&&vet.stars()==2&&vet.colors()==8);
        vet.paint=7;vet.xp=54000;assert(!restore(save(vet)));
        vet.xp=99000;vet.paint=9;assert(vet.colors()==paintCount);
        Game round;round.reset(false);round.winner=0;round.ticks=60*ticksPerSecond;
        round.career.captured=7;round.career.built=18;round.armies[0].combat.kills=20;
        round.practice=true;
        assert(!vet.finish(round,{},21000).total()&&!vet.tourProgress[0]);
        round.practice=false;
        auto reward=vet.finish(round,{},21000);
        assert(reward.ribbons==2&&vet.level()>50&&vet.tourProgress[0]==7&&vet.ribbons[1]==1);
        vet.serviceTitle=2;vet.xp=144237;
        round.career.captured=1;round.career.built=0;round.armies[0].combat.kills=0;
        assert(vet.finish(round,{},21008).ribbons==1&&vet.ribbons[0]==1&&!vet.tourProgress[0]);
        assert(vet.stars()>=19&&!vet.points()&&vet.skills==c.skills&&vet.designation()=="Quartermaster  /  1");
        std::istringstream file(save(vet));Commander again;
        assert(again.read(file)&&save(again)==save(vet));
        vet.tourProgress[0]=vet.tour(0).count;
        std::istringstream damaged(save(vet));assert(!again.read(damaged));
        Game field;again.deploy(field);assert(field.career.rank==50&&field.career.skills==c.skills);
    }
    auto full=save(c);
    assert(full.find("ABNER_CAREER 5 ")==0&&restore(full)&&save(c)==full);
    c.academy=16;
    auto combined=save(c);
    assert(restore(combined)&&c.academy==16&&c.skills[Industry]==10);
    combined.replace(0,14,"ABNER_CAREER 4");
    assert(!restore(combined));
    Commander invalid=c;invalid.skills[Industry]=11;invalid.skills[Fortification]=0;
    assert(!restore(save(invalid))&&save(c)!=save(invalid));
    invalid=c;invalid.xp=48000;assert(!restore(save(invalid)));
    Game g;
    c.deploy(g);
    auto& us=g.team[0];auto& port=g.space.ports[0];
    assert(us.crystals==8&&us.biomass==4&&g.stocks[0].pulse==3);
    assert(g.find(0,Jet)&&g.find(0,Boat)&&!g.find(1,Jet)&&!g.find(1,Boat));
    assert(g.career.tech(0,Industry)==4.75f&&!g.career.tech(1,Industry));
    g.career.faction=1;g.career.path=1;
    assert(g.career.tech(0,Industry)==5.75f&&g.career.tech(0,Fortification)==5.75f);
    g.career.faction=g.career.path=0;
    auto& yard=g.add(0,Yard,g.harbor[0]);auto& field=g.add(0,Field,{45,94});
    auto& hq=*g.find(0,HQ);auto& boat=*g.find(0,Boat);
    auto& nearBase=g.add(0,Turret,hq.p+V{10,0});
    auto& farBase=g.add(0,Turret,hq.p+V{25,0});
    auto& enemy=g.add(1,Turret,hq.p+V{8,0});
    hq.hp=boat.hp=nearBase.hp=farBase.hp=enemy.hp=50;
    us.held=1;port.collectors=1;
    g.ticks=60*ticksPerSecond;
    g.career.update(g);
    assert(us.crystals==9&&us.biomass==5&&port.charge==1);
    assert(hq.hp==52&&nearBase.hp==52&&farBase.hp==50&&enemy.hp==50&&boat.hp==53);
    yard.reboot=1;field.reboot=1;g.find(0,Mine)->reboot=1;us.held=0;
    g.ticks*=2;g.career.update(g);
    assert(us.crystals==9&&us.biomass==5&&port.charge==1&&boat.hp==53);
    c.skills.fill(4);c.faction=2;
    g.reset(false);c.deploy(g);
    assert(g.career.tech(0,Maritime)==4.25f&&!g.find(0,Boat));
    assert(!g.find(0,Jet)&&!us.biomass&&!g.stocks[0].pulse&&us.crystals==5);
}
static void checkCareer(){
    checkCareerSkills();
    Commander c;
    Game g;
    auto& a=g.add(0,Tank,{25,90});auto& b=g.add(0,Tank,{25,91});auto& d=g.add(0,Engineer,{27,90});
    g.career.update(g);assert(!a.cohesion&&a.protection()==1);
    g.career.enabled=true;
    g.career.update(g);assert(a.cohesion&&b.cohesion&&d.cohesion&&a.protection()==.94f);
    d.p={100,0};g.career.update(g);assert(!a.cohesion);
    a.partner=b.id;b.partner=a.id;g.career.update(g);assert(a.cohesion&&b.cohesion);
    a.stance=Stance::Defense;assert(fabsf(a.protection()-.846f)<.0001f);
    b.carrier=99;g.career.update(g);assert(!a.cohesion);
    b.carrier=0;g.beacons[0].owner=0;a.p=g.beacons[0].p;
    for(int i=0;i<13;++i)g.career.secured(g,0);
    assert(a.merit==13&&veteran(a)==4&&g.career.captured==13);
    g.reset(false);assert(!g.career.enabled&&g.career.captured==0);
    g.practice=true;g.ticks=1200;g.winner=1;assert(!c.finish(g,{},20000).total());
    g.practice=false;assert(c.finish(g,{},20000).total()>0&&c.history.size()==1);
    g.winner=0;g.difficulty=Difficulty::Hard;
    auto* h=g.find(0,HQ);h->hp=1;
    g.career.income=1000001;g.career.built=1000;g.career.islands=100;g.career.deficit=1000;
    g.career.made[Engineer]=200;g.career.naval=2;g.career.mines=10;
    auto reward=c.finish(g,{},20000);
    assert(reward.medals==31&&reward.mastered==3&&reward.objectives==1450);
    assert(c.finish(g,{},20000).objectives==0);
    assert(c.finish(g,{},20000).objectives==1500);
    c.refresh(20001);assert(!c.progress[1]&&c.progress[4]==3);
    c.refresh(20008);assert(!c.progress[4]&&!c.progress[5]);
    Journal trace;
    for(int n=0;n<1200;++n){g.ticks=200*n;trace.sample(g);}
    trace.sample(g,true);assert(trace.frames.size()<=120&&trace.frames.back().ticks==g.ticks);
    for(int i=0;i<mapCount;++i){
        g.nav.load(MapId(i),123);g.reset(false);g.ticks=1500;g.winner=0;
        c.finish(g,{},20008);
    }
    assert(c.history.size()==10&&c.medals==63&&c.progress[5]==5);
    c.xp=49000;c.skills.fill(3);c.paint=4;c.skin=3;
    for(int i=0;i<mapCount;++i){
        g.nav.load(MapId(i),78321);g.reset(false);c.deploy(g);
        assert(g.find(0,HQ)->tier==2&&g.find(1,HQ)->tier==1&&g.find(0,Engineer));
        assert(g.find(0,Mine)&&g.find(0,Factory)&&g.find(0,Power));
        assert(g.team[0].metal-g.team[1].metal==120&&g.team[0].cap>g.team[1].cap+3);
    }
    c.prestige=1;assert(c.level()==50&&c.points()==35&&c.medals==63&&c.unlocked(25));
    std::ostringstream out;c.write(out);
    Commander restored;std::istringstream in(out.str());assert(restored.read(in));
    std::ostringstream saved;restored.write(saved);assert(saved.str()==out.str());
    std::istringstream truncated(out.str().substr(0,100));assert(!restored.read(truncated)&&restored.prestige==1);
    std::cout<<"Career ranks, daily and weekly rewards, cohesion, veterans, prestige and ten battle journals passed\n";
}
