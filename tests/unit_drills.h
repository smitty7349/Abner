#pragma once
#include "academy.h"
#include "army_report.h"

static void unitDrillTests(){
    using namespace riven;
    Game g;
    g.stationary=true;
    g.bots[0]=g.bots[1]=false;
    static_assert(Academy::count==Commander::exerciseCount&&std::size(academyUnits)==std::size(roster));
    std::array<int,MeshCount> cursors{};
    cursors.fill(-1);
    std::array<int,Academy::count> slots{};
    for(Academy course;course.cursor<course.count;++course.cursor){
        assert(course.id()>=0&&course.id()<course.count);
        ++slots[course.id()];
        assert(slots[course.id()]==1);
        assert(*course.brief().title&&course.cursor<course.limit(course.chapter()));
        if(course.unit()!=MeshCount){
            assert(cursors[course.unit()]==-1);
            cursors[course.unit()]=course.cursor;
        }
    }
    int count=0;
    for(auto k:roster){
        assert(cursors[k]>=0);
        if(k==Engineer)continue; // Covered by the base-building lessons.
        ++count;
        Academy course;
        course.cursor=cursors[k];
        assert(course.unitDrill());
        auto& brief=course.brief();
        assert(string(brief.title).size()<=35);
        for(auto text:{brief.why,brief.action,brief.takeaway})assert(*text&&string(text).size()<=100);
        Drill& d=course.drill;
        auto start=[&]{
            g.reset(MatchMode::Classic);
            course.setup(g);
            auto* p=g.get(d.player);
            assert(p&&p->k==k&&p->up()&&!p->side&&p->orders.empty());
            assert(g.team[0].freePower()>=0&&dist(p->p,d.target)<=36);
            if(k==Salvager)assert(p->tier==3&&g.recovery.wrecks.size()==1);
            else if(k==Sweeper)assert(g.pulses.size()==2);
            else if(k==Valkyrie)assert(g.get(d.ally)&&g.get(d.extra));
            else{
                auto* foe=g.get(d.enemy);
                assert(foe&&foe->side==1&&(transport(k)||g.seen(*foe,0)==2));
            }
            return p;
        };
        auto advance=[&](int seconds){
            for(int tick=0;tick<seconds*ticksPerSecond;++tick){
                g.step();
                if(int status=course.result(g,{}))return status;
                if(!(tick%ticksPerSecond)){
                    auto message=course.instruction(g);
                    assert(!message.empty()&&message.size()<=100);
                }
            }
            return 0;
        };
        // Fire-at-will, opposing attacks and natural capture progress alone
        // must never earn credit. A fallen support target means retry.
        start();
        assert(advance(45)<=0);
        auto* lost=start();
        g.hit(*lost,50000);
        assert(advance(1)==-1);
        for(int delay:{0,10}){
            auto* p=start();
            assert(advance(delay)==0);
            if(transport(k)){
                assert(g.cargoCount(*p)==p->seats());
                assert(g.deliver(*p,d.target,2).empty());
            }else if(k==Salvager){
                assert(g.recovery.order(g,*p,d.target));
            }else{
                if(k==Sub)assert(g.surge(*p));
                int focus=k==ShieldPack||k==Fortress||k==Valkyrie?d.ally:d.enemy;
                assert(g.command(*p,d.target,false,focus));
            }
            assert(advance(25)==1);
            p=g.get(d.player);
            assert(p&&(!d.ally||g.get(d.ally)));
            if(transport(k))assert(g.armies[0].landings==p->seats()&&g.beacons[2].owner==0);
            else if(k==ShieldPack||k==Fortress)assert(g.get(d.ally)->absorbed>0&&p->shield<p->shieldLimit());
            else if(k==GhostSub||k==Mole)assert(g.get(d.enemy)&&g.get(d.enemy)->disabledUntil>g.ticks);
            else if(k==Salvager)assert(g.recovery.wrecks.empty()&&g.find(0,Tank)&&g.find(0,Tank)->rebuilt);
            else if(k==Sweeper)assert(g.pulses.empty()&&p->hp==p->type().hp);
            else if(k==Valkyrie)assert(g.get(d.ally)->hp==spec[Tank].hp&&dist(g.get(d.extra)->p,d.target)>12);
            else assert(!g.get(d.enemy));
            if(k==Eclipse)assert(d.stamp&&g.team[1].satellites[0].until<d.stamp);
            if(k==Vanguard)assert(!g.get(d.extra));
            if(k==Bomber)assert(!g.get(d.extra)&&p->returning);
            if(k==Sub)assert(p->hp>90&&p->tideReady>g.ticks);
            if(flagship(k))assert(d.phase==7);
        }
        if(k==Sub){
            auto* p=start();
            assert(g.command(*p,d.target,false,d.enemy));
            assert(advance(10)==0&&!g.get(d.enemy));
            assert(g.surge(*p)&&advance(1)==1);
        }
    }
    assert(count==28);
    std::cout<<"All 28 unit drills passed with immediate and delayed orders, idle and retry checks\n";
}
