#pragma once
#include "commander.h"

static void combatCareerTests(){
    using namespace riven;
    auto save=[](const Commander& c){std::ostringstream out;c.write(out);return out.str();};
    auto load=[](Commander& c,const string& data){std::istringstream in(data);return c.read(in);};
    Game g;
    g.ticks=60*ticksPerSecond;g.winner=1;
    Commander c;
    // Migrate an old measured result without representing its missing economy as zero.
    Journal old;
    old.measured=true;old.sample(g,true);old.armies[0].trained[Salvager]=1;
    c.history.push_front(old);
    string legacy=save(c);
    assert(legacy.find("ABNER_CAREER 6 ")==0&&load(c,legacy)&&save(c)==legacy);
    assert(c.history.front().measured&&!c.history.front().economy);

    auto& us=g.armies[0].combat;
    us.kills=24;us.destroyedValue=3000;us.bounty=423;us.salvage=4999;
    us.xp=217;us.veterans=24;us.upgraded=4;us.partial=true;
    auto& them=g.armies[1].combat;
    them.kills=1;them.destroyedValue=1450;them.flagships=1;them.bounty=145;them.partial=true;
    g.career.income=100.75f;g.team[0].trees=2;g.team[0].rocks=3;
    g.practice=true;
    assert(!c.finish(g,{},20000).total()&&save(c)==legacy);
    g.practice=false;g.bots[0]=true;
    assert(!c.finish(g,{},20000).total()&&save(c)==legacy);
    g.bots[0]=false;
    auto first=c.finish(g,{},20000);
    assert(!first.medals&&first.combat==217&&c.xp==first.base+217);
    assert(c.metal==100+8+423+4999&&c.earnings==c.metal);
    assert(!c.flagships&&c.veterans==24&&c.salvage==4999);
    string partial=save(c);
    assert(partial.find("ABNER_CAREER 7 ")==0&&load(c,partial)&&save(c)==partial);
    const auto& saved=c.history.front();
    assert(saved.economy&&saved.xp==first.total()&&!c.history.back().economy);
    assert(saved.armies[0].combat.partial&&saved.armies[0].combat.upgraded==4);
    assert(saved.armies[1].combat.bounty==145&&saved.armies[1].combat.flagships==1);

    us.kills=1;us.destroyedValue=1450;us.flagships=1;us.veterans=1;us.upgraded=0;
    us.bounty=200;us.salvage=1;us.xp=1000;us.partial=false;
    them={};
    auto second=c.finish(g,{},20000);
    assert(second.medals==(64|128|256)&&second.total()==second.base+1000+1500);
    assert(c.xp==first.total()+second.total()&&c.veterans==25&&c.salvage==5000);
    assert(!c.finish(g,{},20000).medals&&c.flagships==2&&c.veterans==26);
    c.title=medalCount;c.xp=54000;c.prestige=1;
    string prestige=save(c);
    assert(load(c,prestige)&&save(c)==prestige&&c.prestige==1&&c.level()==55&&c.stars()==1);
    assert(c.medals==second.medals&&c.title==9&&c.salvage==5001);
    assert(!c.finish(g,{},20000).medals);

    // Damaged histories must not replace a good profile.
    string good=save(c);
    Commander broken=c;
    broken.history.front().armies[0].combat.xp=1001;
    assert(!load(c,save(broken))&&save(c)==good);
    broken=c;broken.history.front().armies[1].combat.veterans=1;
    assert(!load(c,save(broken))&&save(c)==good);
    broken=c;broken.salvage=-1;
    assert(!load(c,save(broken))&&save(c)==good);
    broken=c;broken.flagships=0;
    assert(!load(c,save(broken))&&save(c)==good);
    std::cout<<"Combat XP, lifetime earnings, medals, prestige and mixed journal versions passed\n";
}
