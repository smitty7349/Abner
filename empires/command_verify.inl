    // Exercise actual map orders and panel hit targets in a disposable coastal district.
    {
        start(w,51703,0,2,2,false,1);enter();
        const int qaHarbor=w.home(0);
        auto& townPort=w.tiles[qaHarbor];
        w.civ[0].tech=(1<<TechCount)-1;
        w.civ[0].money=1100;
        auto prepare=[&](int hex,int terrain){
            auto& tile=w.tiles[hex];tile={};tile.owner=0;tile.terrain=terrain;tile.district=qaHarbor;
            if(!terrain){tile.improvement=Crops;tile.paved=true;}
        };
        for(int hex:nearTiles(qaHarbor))prepare(hex,0);
        for(int d=2;d<=4;++d)prepare(qaHarbor+d,d==4?6:0);
        sight(w);focus(qaHarbor);key('O');key('F');
        bool plannedSea=false;
        for(const auto& job:worksForecast)plannedSea|=job.to==qaHarbor+4&&job.project==Fishery;
        expect(panel==Works&&plannedSea,"National Auto plans a distant coastal fishery");
        photo(L"auto-coast.png");key(VK_ESCAPE);key('6');engage(qaHarbor+4);
        expect(selection==qaHarbor+4&&w.tiles[qaHarbor+3].workers,"Worker sent to water stops at the shore");
        render();click({1200,488});
        expect(w.tiles[qaHarbor+4].improvement==Fishery&&w.civ[0].money==1092,"Water inspector builds a fishery from land");
        townPort.built=buildingBit(Airstrip)|buildingBit(Airbase)|buildingBit(Harbor)|buildingBit(DeepHarbor)|buildingBit(NavalStation);
        prepare(qaHarbor+1,6);prepare(qaHarbor+2,6);
        sight(w);focus(qaHarbor);key(VK_F4);render();click({360,284});
        expect(panel==Operations&&townPort.project==PatrolBoat,"F4 queues a patrol boat at a naval station");
        key(VK_ESCAPE);order(Rush,qaHarbor,0);key(VK_F3);
        expect(selection==qaHarbor+1&&w.tiles[selection].ship==0,"F3 finds the new ship on the water");
        engage(qaHarbor+2);
        expect(selection==qaHarbor+2&&w.tiles[selection].sailed,"Patrol boat sails independently of tile ownership");
        message.clear();photo(L"patrol.png");
        townPort.fighters=townPort.bombers=1;
        for(int d=3;d<=4;++d){
            auto& foe=w.tiles[qaHarbor+d];foe={};foe.owner=1;foe.army=4;
        }
        w.links[0][1].war=w.links[1][0].war=true;
        sight(w);focus(qaHarbor);key(VK_RETURN);key(VK_F4);render();
        expect(selection==qaHarbor&&panel==Operations,"Turn review can jump to an available airbase");
        photo(L"operations.png");render();click({980,635});
        expect(aim==Bombers&&panel==None,"Bomb area enters target selection");
        mouse=center(cam,qaHarbor+3);photo(L"air-target.png");render();click(mouse);
        expect(aim<0&&townPort.bombersUsed==1&&w.tiles[qaHarbor+3].army==3&&w.tiles[qaHarbor+4].army==3,"A bomber hits two hostile stacks and returns");
        townPort.army=2;townPort.specialists={0,1,0,1};focus(qaHarbor);key('3');key('Q');
        expect(aim==Ranger,"Q aims a ranged archer volley");render();click(center(cam,qaHarbor+3));
        expect(aim<0&&selection==qaHarbor&&w.tiles[qaHarbor+3].army==2,"Archers fire three hexes without advancing");
        key('5');key('Q');expect(aim==Gun,"Q aims artillery");
        render();click(center(cam,qaHarbor+4));
        expect(aim<0&&selection==qaHarbor&&w.tiles[qaHarbor+4].army<3&&w.tiles[qaHarbor+4].owner==1,"Artillery fires four hexes without occupying the target");
    }
