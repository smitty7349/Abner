static void fieldTests(){
    {
        Game g;g.bots[1]=false;
        auto& w=g.add(0,Engineer,{44,106});
        auto& helper=g.add(0,Engineer,{50,108});
        V site=w.p;
        assert(!g.waterTile(site));
        assert(!g.placePulse(*g.find(0,HQ),site,true).empty());
        assert(!g.placePulse(w,{1,2},false).empty());
        assert(!g.placePulse(w,g.add(0,Power,{44,99}).p,false).empty());
        g.team[0].metal=pulseCost-1;
        assert(g.placePulse(w,site,false).empty()&&w.orders.empty());
        assert(g.placePulse(w,site,true).empty()&&g.pulseCount(0)==1);
        assert(!g.placePulse(helper,site,true).empty());
        assert(g.placePulse(w,site+V{8,0},true).empty()&&w.orders.size()==2);
        for(int i=0;i<80;++i)g.walk(w);
        assert(g.pulses.empty()&&w.orders.front().pulse==0);
        g.team[0].metal=pulseCost;
        for(int i=1;i<3*ticksPerSecond;++i)g.walk(w);
        assert(g.pulses.empty()&&g.team[0].metal==pulseCost);
        g.walk(w);
        assert(g.pulses.size()==1&&!g.pulses.front().water&&g.team[0].metal==0);
        assert(g.pulseCount(0)==2&&w.orders.size()==1);
        g.command(w,site);
        assert(g.pulseCount(0)==1);
        // Teammates, air units, cargo and buildings leave a ground tile intact.
        auto& air=g.add(1,Ferry,site);
        auto& passenger=g.add(1,Tank,site);passenger.carrier=air.id;
        auto& building=g.add(1,Radar,site);
        g.step();
        assert(g.pulses.size()==1);
        V loc=site;
        auto& tank=g.add(1,Tank,loc);
        auto& other=g.add(1,Truck,loc+V{1,0});
        auto& distantTruck=g.add(1,Truck,loc+V{6,0});
        tank.cd=other.cd=distantTruck.cd=10;
        g.step();
        assert(g.pulses.empty()&&g.pulseCount(0)==0&&!g.fx.empty());
        assert(tank.hp<spec[Tank].hp&&other.hp<spec[Truck].hp&&distantTruck.hp==spec[Truck].hp);
        assert(w.hp==spec[Engineer].hp&&air.hp==spec[Ferry].hp&&passenger.hp==spec[Tank].hp&&building.hp==spec[Radar].hp);
        float health=tank.hp;g.step();assert(tank.hp==health);
    }
    {
        Game g;g.bots[1]=false;
        V p=g.nav.snap({34,67},Sea);
        assert(g.waterTile(p));
        auto& w=g.add(1,Engineer,p);
        assert(g.placePulse(w,p,true).empty());
        for(int i=0;i<3*ticksPerSecond;++i)g.walk(w);
        assert(g.pulses.size()==1&&g.pulses[0].water&&g.pulses[0].side==1);
        auto& sub=g.add(0,Sub,p);
        auto& boat=g.add(0,Boat,p);
        auto& ally=g.add(1,Boat,p);
        sub.cd=boat.cd=ally.cd=10;
        g.step();
        assert(g.pulses.empty()&&sub.hp==spec[Sub].hp-pulseDamage);
        assert(boat.hp==spec[Boat].hp-pulseDamage&&ally.hp==spec[Boat].hp);
    }
    {
        Game g;
        auto& w=g.add(0,Engineer,{40,104});
        V site=w.p;
        assert(g.placePulse(w,site,true).empty());
        g.add(0,Power,site);
        float metal=g.team[0].metal;
        for(int i=0;i<70;++i)g.walk(w);
        assert(w.orders.empty()&&g.pulses.empty()&&g.blockedSites==1&&g.team[0].metal==metal);
        for(int i=0;i<pulseLimit;++i)assert(g.placePulse(w,{10+5.f*(i%12),44+5.f*(i/12)},true).empty());
        assert(!g.placePulse(w,{86,44},true).empty()&&g.pulseCount(0)==pulseLimit);
        auto& enemy=g.add(1,Engineer,{10,44});
        assert(g.placePulse(enemy,enemy.p,true).empty());
        for(int i=0;i<70;++i)g.walk(enemy);
        assert(g.pulseCount(1)==1&&g.pulses.size()==1);
        assert(!g.retirePulse(0,enemy.p)&&g.pulses.size()==1);
        float paid=g.team[1].metal;
        assert(g.retirePulse(1,enemy.p)&&g.pulses.empty()&&g.team[1].metal==paid);
        assert(g.placePulse(enemy,enemy.p,true).empty());
        for(int i=0;i<70;++i)g.walk(enemy);
        g.reset(false);
        assert(g.pulses.empty()&&g.pulseCount(0)==0);
    }
    {
        // Cross the coastline on one trip, then return to the previous route.
        Game g;g.bots[1]=false;
        V coast=g.nav.snap({43,88},Land),water=g.nav.snap({34,67},Sea);
        auto& worker=g.add(0,Engineer,coast);
        assert(g.placePulse(worker,coast,true).empty());
        assert(g.placePulse(worker,water,true).empty());
        assert(g.command(worker,coast,true));
        for(int i=0;i<30*ticksPerSecond&&worker.orders.size();++i)g.step();
        assert(worker.orders.empty()&&dist(worker.p,coast)<2);
        assert(g.pulses.size()==2&&!g.pulses[0].water&&g.pulses[1].water);
    }
    {
        Game g;
        auto& w=g.add(0,Engineer,{44,106});
        g.add(0,Engineer,{46,106});
        g.add(0,Engineer,{46,107});
        assert(g.placePulse(w,w.p,true).empty());
        for(int i=0;i<55;++i)g.walk(w);
        assert(!g.pulses.empty());
    }
    std::cout<<"Pulse and Echo mines, crew queues, terrain, funding, slots, single use and reset passed\n";
}
