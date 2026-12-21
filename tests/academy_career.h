#pragma once
#include "commander.h"
#include <sstream>

static void academyCareerTests(){
    using namespace riven;
    auto encode=[](const Commander& c){
        std::ostringstream out;c.write(out);return out.str();
    };
    Commander player;
    for(int id:{-1,Commander::exerciseCount,63,64,2147483647})assert(!player.completeExercise(id));
    assert(!player.academy&&!player.xp);
    assert(player.completeExercise(0)==100&&!player.completeExercise(0));
    assert(player.completeExercise(29)==500&&!player.completeExercise(29));
    assert(player.xp==600&&player.academy==((1<<29)|1)&&player.history.empty());
    for(int id=1;id<29;++id)assert(player.completeExercise(id)==100);
    assert(player.xp==3400&&player.level()==4&&player.points()==3);
    const auto original=encode(player);
    std::istringstream input(original);
    Commander copy;
    assert(copy.read(input)&&copy.academy==(1<<30)-1&&encode(copy)==original);
    for(int id=30;id<42;++id)
        assert(player.completeExercise(id)==100&&!player.completeExercise(id));
    assert(player.xp==4600&&player.level()==5&&player.points()==4);
    const auto full=encode(player);
    std::istringstream all(full);
    assert(full.find("ABNER_CAREER 6 ")==0&&copy.read(all)&&encode(copy)==full);
    assert(copy.academy==(1ULL<<42)-1&&bitCount(copy.academy)==42);
    for(auto mask:{"-1","4398046511104","18446744073709551616","?"}){
        auto invalid=full;
        size_t first=invalid.find('\n')+1;
        invalid.replace(first,invalid.find('\n',first)-first,mask);
        std::istringstream broken(invalid);
        assert(!copy.read(broken)&&encode(copy)==full);
    }
    for(int id:{42,43})assert(player.completeExercise(id)==100&&!player.completeExercise(id));
    auto newCourse=encode(player);std::istringstream upgradedCourse(newCourse);
    assert(newCourse.find("ABNER_CAREER 9 ")==0&&copy.read(upgradedCourse)&&encode(copy)==newCourse);
    assert(copy.academy==(1ULL<<Commander::exerciseCount)-1&&bitCount(copy.academy)==44&&copy.xp==4800);
    size_t maskLine=newCourse.find('\n',newCourse.find('\n')+1)+1;
    newCourse.replace(maskLine,newCourse.find('\n',maskLine)-maskLine,std::to_string(1ULL<<Commander::exerciseCount));
    std::istringstream invalidCourse(newCourse);assert(!copy.read(invalidCourse));
    copy.xp=49000;
    assert(!copy.completeExercise(42)&&!copy.completeExercise(43));
    assert(copy.level()==50&&copy.xp==49000&&!copy.completeExercise(29)&&!copy.completeExercise(41)&&copy.academy==player.academy);
    Commander capped;capped.xp=serviceLimit-3;
    assert(capped.completeExercise(29)==3&&capped.xp==serviceLimit);
    assert(!capped.completeExercise(2)&&(capped.academy&(1<<2)));

    // Loading an old profile resets only the new milestones. The first
    // completed exercise must carry existing leader data and saves forward.
    for(int version:{1,2,3}){
        Commander legacy;legacy.xp=900;legacy.lastCheckpoint=123;
        if(version==3){legacy.faction=1;legacy.service[1]=2;legacy.visit(1);}
        auto before=encode(legacy);
        if(version==1)before.replace(0,14,"ABNER_CAREER 1");
        std::istringstream old(before);
        assert(copy.read(old)&&copy.xp==900&&!copy.academy&&copy.lastCheckpoint==123);
        assert(copy.completeExercise(4)==100&&copy.level()==2);
        auto saved=encode(copy);
        assert(saved.find("ABNER_CAREER 4 123\n16\n")==0);
        std::istringstream upgraded(saved);
        Commander restored;
        assert(restored.read(upgraded)&&!restored.completeExercise(4)&&restored.xp==1000);
        assert(restored.service==legacy.service&&restored.world.planet==legacy.world.planet);
        assert(encode(restored)==saved);
        for(auto mask:{"-1","0","1073741824","99999999999","?"}){
            auto invalid=saved;
            invalid.replace(saved.find('\n')+1,2,mask);
            std::istringstream broken(invalid);
            assert(!restored.read(broken)&&encode(restored)==saved);
        }
    }
    std::cout<<"Academy progression, first-clear XP, legacy saves and service progression passed\n";
}
