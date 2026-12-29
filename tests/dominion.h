#pragma once
#include "../src/dominion.h"
#include <sstream>

static void checkDominion(){
    using namespace riven;
    auto save=[](const Dominion& d){
        std::ostringstream stream;d.write(stream);return stream.str();
    };
    auto checkSave=[&](const Dominion& d){
        std::istringstream stream(save(d));
        Dominion copy;
        assert(copy.read(stream));
        assert(save(copy)==save(d));
        assert(copy.next()==d.next());
    };
    Dominion d;
    assert(d.next()==0&&d.playable(0)&&!d.playable(-1)&&!d.playable(mapCount));
    assert(!d.playable(1)&&!d.playable(24)&&!d.bonus()&&!d.relics());
    assert(!d.linked(4,5)&&d.linked(1,6)&&d.linked(23,24));
    assert(d.neighbor(4,1,0)==4&&d.neighbor(12,0,-1)==17&&d.neighbor(0,0,1)==0);
    d.finish(1,true);
    assert(!d.turns);
    d.finish(0,false);
    assert(d.turns==1&&d.next()==0&&!d.owned());
    d.finish(0,true);
    assert(d.owned()==1&&d.playable(1)&&d.playable(5)&&!d.playable(6));
    assert(std::count(d.owner.begin(),d.owner.end(),-1)==20);
    for(int id=0;id<mapCount;++id){
        assert(validRules(d.mode(id),d.rules(id)));
        assert((d.mode(id)==MatchMode::Frontier)==battlefields[id].frontier);
        assert((d.sides(id)>2)==battlefields[id].frontier);
    }
    assert(d.sides(24)==4&&d.rules(24).outposts==20);

    // The recommended route can reach the finale, even after a lost battle.
    bool defended=false,ignored=false;
    while(!d.complete()){
        int id=d.next();
        assert(d.turns<45&&d.playable(id));
        assert(d.rival(id)>=Vale&&d.rival(id)<=Orin);
        if(d.threat>=0){
            assert(id==d.threat&&id!=0&&d.owner[id]==0);
            int attacker=d.invader,held=d.owned();
            Dominion lost=d;
            lost.finish(id,false);
            assert(lost.owner[id]==attacker&&lost.lost==id&&lost.owned()==held-1);
            checkSave(lost);
            for(int j=0;j<mapCount;++j)if(j!=id&&d.playable(j)){
                Dominion bypass=d;
                bypass.finish(j,true);
                assert(bypass.owner[id]==attacker&&bypass.owner[j]==0&&bypass.lost==id);
                checkSave(bypass);
                ignored=true;
            }
            defended=true;
        }
        if(id==d.stronghold){
            assert(d.relics()==3&&d.owned()>=d.target&&d.bonus()==120+12*(d.owned()-1));
            Game g;g.stationary=true;g.players=d.sides(id);
            g.nav.load(MapId(id));g.reset(d.mode(id),d.rules(id));
            d.apply(g,id);
            assert(g.career.enabled&&g.career.province==id&&g.career.rival==Orin);
            assert(g.team[0].metal==g.rules.metal+d.bonus());
            assert(g.find(0,Engineer)&&g.find(0,Power)&&g.team[0].cap>g.team[1].cap);
            assert(!g.find(1,Engineer)&&!g.find(1,Power)&&g.beacons.size()==20);
        }
        d.finish(id,true);
        checkSave(d);
    }
    assert(defended&&ignored&&d.complete());
    for(int i=0;i<mapCount;++i)assert(!d.playable(i));
    auto end=save(d);
    d.finish(0,false);
    std::istringstream truncated(end.substr(0,end.size()-5));
    assert(!d.read(truncated)&&save(d)==end);
    Dominion bad;
    bad.owner[0]=bad.owner[6]=0;bad.turns=2;
    std::istringstream disconnected(save(bad));
    assert(!d.read(disconnected)&&save(d)==end);

    // Same budget and map. Each rival invests in its own first specialty.
    for(int style=0;style<=Orin;++style){
        Game g;g.stationary=true;g.reset(false);
        g.career.enabled=style!=0;g.career.rival=style?style:Vale;
        g.add(1,Engineer,g.nav.home(1));
        g.add(1,Factory,g.nav.local({40,100},1));
        g.add(1,Power,g.nav.local({24,106},1));
        for(int i=0;i<2;++i)g.add(1,Mine,g.seams[g.seamsPerSide+i]);
        g.team[1].metal=2000;g.economy();g.bot(1);
        Kind expected=style==Vale?Field:style==Ibis?Yard:style==Orin?ShieldHub:Mine;
        if(expected==Mine)assert(std::count_if(g.all.begin(),g.all.end(),[](auto& e){return e.k==Mine;})==3);
        else assert(g.find(1,expected,false));
    }
    assert(rivalAt(Orin,1)==Orin&&rivalAt(Orin,2)==Vale&&rivalAt(Orin,3)==Ibis);
}
