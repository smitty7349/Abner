    // Exercise the atlas finders, both ways to build and the replacement guard.
    {
        start(w,51703,1,2,2,false,1);enter();
        int capitalHex=w.home(0),goldHex=capitalHex+1,oasisHex=capitalHex+2;
        w.civ[0].money=160;
        w.civ[0].tech=(1<<TechCount)-1;
        for(int qaDune:{goldHex,oasisHex,capitalHex+3}){
            auto& dune=w.tiles[qaDune];dune={};dune.owner=0;dune.district=capitalHex;
            dune.terrain=3;dune.workers=1;
        }
        auto& deposit=w.tiles[goldHex];deposit.resource=DuneGold;
        auto& pool=w.tiles[oasisHex];pool.resource=DuneOasis;
        mouse={-100,-100};sight(w);focus(capitalHex);key('C');render();click({1059,736});
        expect(panel==None&&selection==goldHex,"Find gold through Cities");
        render();click({1310,466});
        expect(deposit.improvement==Quarry&&w.civ[0].money==152,"Mine dune gold in the inspector");
        key('C');render();click({1158,736});
        expect(panel==None&&selection==oasisHex,"Find an oasis through Cities");
        key('F');render();click({700,406});
        expect(pool.improvement==Crops&&w.civ[0].money==144,"Farm an oasis in Local works");
        key(VK_ESCAPE);focus(capitalHex+3);key('F');render();click({921,406});
        render();click({1150,406});
        auto& post=w.tiles[capitalHex+3];
        expect(post.improvement==TradingPost&&post.road()&&w.civ[0].money==128,"Trading post and road on a dune");
        expect(mapBenefit(w,capitalHex+3).find("+4 cr")!=string::npos,"Inspector combines trading post and road credits");
        key(VK_ESCAPE);focus(oasisHex);message.clear();photo(L"desert-post.png");
        key('F');photo(L"desert-works.png");key(VK_ESCAPE);
        focus(capitalHex+3);render();click({1340,510});
        expect(panel==Works&&replaceSite==capitalHex+3&&w.civ[0].money==128,"Review a solar replacement before spending credits");
        photo(L"desert-replace.png");render();click({1000,403});
        expect(replaceSite<0&&post.improvement==TradingPost&&buildsLeft(post)==1,"Cancel a replacement without losing work");
        render();click({1030,406});render();click({1150,406});
        expect(post.improvement==SolarFarm&&post.road()&&w.civ[0].money==120,"Replace a trading post with solar and keep its road");
        expect(mapBenefit(w,capitalHex+3).find("+2 cr")!=string::npos&&mapBenefit(w,capitalHex+3).find("+3 work")!=string::npos,"Inspector separates treasury and city yields");
        key(VK_ESCAPE);focus(oasisHex);message.clear();photo(L"desert-district.png");
        key(VK_F1);render();click({335,746});
        expect(panel==Guide&&guide==15,"Open Developing dunes in the field guide");
        mouse={-100,-100};photo(L"desert-guide.png");key(VK_ESCAPE);
    }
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
        for(int hex:w.nearTiles(qaHarbor))prepare(hex,0);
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
        sight(w);focus(qaHarbor);message.clear();photo(L"airbase.png");key(VK_RETURN);key(VK_F4);render();
        expect(selection==qaHarbor&&panel==Operations,"Turn review can jump to an available airbase");
        photo(L"operations.png");render();click({1108,332});
        expect(aim==Bombers&&panel==None,"Bomb area enters target selection");
        mouse=center(cam,qaHarbor+3);photo(L"air-target.png");
        render();click({1260,765});
        expect(panel==Operations&&opsTab==1&&aim<0&&!townPort.bombersUsed,"Change aircraft without spending a flight");
        render();click({1108,332});mouse=center(cam,qaHarbor+3);render();click(mouse);
        expect(aim<0&&townPort.bombersUsed==1&&w.tiles[qaHarbor+3].army==3&&w.tiles[qaHarbor+4].army==3,"A bomber hits two hostile stacks and returns");
        townPort.army=2;townPort.specialists={0,1,0,1};focus(qaHarbor);key('3');key('Q');
        expect(aim==Ranger,"Q aims a ranged archer volley");render();click(center(cam,qaHarbor+3));
        expect(aim<0&&selection==qaHarbor&&w.tiles[qaHarbor+3].army==2,"Archers fire three hexes without advancing");
        key('5');key('Q');expect(aim==Gun,"Q aims artillery");
        render();click(center(cam,qaHarbor+4));
        expect(aim<0&&selection==qaHarbor&&w.tiles[qaHarbor+4].army<3&&w.tiles[qaHarbor+4].owner==1,"Artillery fires four hexes without occupying the target");

        // Verify all service pages and order dispatch through the actual hotkeys.
        townPort.built|=buildingBit(Barracks)|buildingBit(Garrison)|buildingBit(WarCollege)|
            buildingBit(Mill)|buildingBit(Factory)|buildingBit(Grid)|buildingBit(AirCommand);
        townPort.project=Idle;townPort.pending={};townPort.works=0;
        w.civ[0].officers=true;
        key('T');key(VK_TAB);key(VK_NEXT);key(VK_NEXT);
        expect(trainingChoices().size()==Units&&trainingPage==2&&trainingChoices().back()==Walker,
               "Every soldier and civilian is listed in three training pages");
        message.clear();mouse={-100,-100};photo(L"advanced-training.png");key('6');
        expect(townPort.project==Walkers,"Queue a siege walker from page three");
        key(VK_ESCAPE);key(VK_F4);key(VK_TAB);key(VK_TAB);photo(L"sailing.png");key(VK_NEXT);
        expect(opsTab==0&&opsPage==1&&operationsChoices().size()==12,"F4 provides all twelve ship types");
        mouse={829,306};photo(L"fleet-training.png");key('4');key(VK_TAB);
        message.clear();mouse={330,406};photo(L"air-training.png");
        mouse={329,601};photo(L"electronic.png");key('8');
        expect(queuedProject(townPort,1)==Minelayer&&queuedProject(townPort,2)==Interceptor,
               "The shipyard and airfield queue specialist units in the same city");
        key(VK_TAB);expect(operationsChoices().size()==3,"Space projects remain reachable");key(VK_ESCAPE);
        townPort.specialists={};townPort.army=10;townPort.moved={};townPort.movedGrads={};
        for(int type:{Scout,Ranger,Gun,Spear,Cavalry,ShieldGuard,Marine,Engineer,Rocket})townPort.specialists[type-1]=1;
        focus(qaHarbor);key('5');key(VK_OEM_6);
        expect(detachment==Spear,"Cycle to a present specialist without selecting absent groups");
        key('Q');expect((townPort.reactions&(1<<Spear))!=0,"Q braces spearmen");
        key('6');expect(detachment==Worker&&groupPage==1,"Workers keep key six in a large stack");
        key(VK_OEM_4);expect(detachment==Rocket,"Cycle backward to a rocket battery");key('Q');
        expect(aim==Rocket,"Rocket battery enters ranged targeting");key(VK_ESCAPE);
        message.clear();photo(L"mixed-company.png");
        key('U');key(VK_NEXT);photo(L"extended-roster.png");key(VK_ESCAPE);
        auto& vessel=w.tiles[qaHarbor+1];
        vessel.ship=0;vessel.vessel=Transport;vessel.hull=hullMax(Transport);vessel.sailed=false;
        focus(qaHarbor+1);key('Q');
        expect(aim==PatrolBoat,"Q targets a special ship order");
        render();click(center(cam,qaHarbor));
        expect(aim<0&&vessel.cargo[Marine]==1&&townPort.army==7,"A transport loads three troops, marines first");
        message.clear();photo(L"transport-manifest.png");
        vessel.cargo={};vessel.cargoGrads={};vessel.vessel=Carrier;vessel.deckFighters=1;vessel.sailed=false;
        vessel.hull=hullMax(Carrier);message.clear();mouse={-100,-100};photo(L"carrier.png");
        key(VK_F4);photo(L"flight-deck.png");render();key('1');expect(aim==Fighters,"Launch an embarked aircraft from its deck");
        key(VK_ESCAPE);
    }
    // Inspect the real board painter at normal scale and maximum zoom.
    {
        start(w,51703,1,4,1,false,1);
        const int bay=6*Cols+9;
        for(int y=-3;y<=3;++y)for(int x=-4;x<=4;++x){
            auto& tile=w.tiles[bay+y*Cols+x];
            tile={};tile.terrain=6;tile.seen=17;
        }
        int index=0;
        for(int p:{Galley,Frigate,Privateer,Transport,PatrolBoat,Submarine,Battleship,Carrier,Tender,Destroyer,Cruiser,Minelayer}){
            auto& tile=w.tiles[bay+(index/4-1)*Cols+index%4-2];
            tile.ship=(index+2)%4;tile.vessel=p;tile.hull=hullMax(p);
            if(p==Carrier){tile.deckFighters=1;tile.deckTorpedoes=1;}
            ++index;
        }
        enter();focus(bay);mouse={-100,-100};
        expect(shipVisible(w,0,bay)&&w.tiles[bay].vessel==Battleship,"Inspect a battleship in a mixed fleet");
        photo(L"fleet.png");zoom(4,center(cam,bay));photo(L"battleship.png");
    }
