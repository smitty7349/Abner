{
        start(w,51703,0,2,2,false,1);
        enter();mouse={-100,-100};message.clear();
        int startHex=w.home(0),town=startHex+3;
        auto& city=w.tiles[town];city={};city.owner=0;city.name=5;city.pop=1;
        for(int j:w.nearTiles(town))w.tiles[j]={};
        sight(w);focus(town);key('B');render();
        auto enabled=[&](Pt point){
            for(auto it=hits.rbegin();it!=hits.rend();++it)if(it->rect.has(point))return bool(it->fn);
            return false;
        };
        const Pt marketAt{460,349},portAt{460,481};
        expect(panel==Industry&&enabled({460,277})&&!enabled(marketAt)&&!enabled(portAt),
               "Young city distinguishes available projects from missing research and coast");
        photo(L"building-locks.png");
        click(marketAt);
        expect(!city.project&&message.find("Writing")!=string::npos,"Disabled Market explains its research without queuing");
        message.clear();click({943,150});render();
        expect(availableBuildingsOnly&&!enabled({460,481})&&enabled({875,277}),"Can build compacts the available cards");
        photo(L"building-filter.png");
        click({875,277});
        expect(city.project==Fort,"A filtered click queues the displayed building");
        cancelProject(w,town,0);key(VK_TAB);
        w.civ[0].tech=(1<<Writing)|(1<<Banking)|(1<<Sailing)|(1<<Irrigation);
        render();expect(!availableBuildingsOnly&&enabled(marketAt)&&!enabled(portAt),
            "Research opens a Market and leaves an inland Port locked");
        city.built=buildingBit(Market);render();
        expect(!enabled(marketAt),"A small city needs population or a Bank supplier");
        auto& lender=w.tiles[startHex];
        lender.built=buildingBit(Market)|buildingBit(Bank)|buildingBit(School)|buildingBit(Temple);
        for(int j:{startHex+1,startHex+2}){
            auto& route=w.tiles[j];route={};route.owner=0;route.improvement=Road;
        }
        render();expect(enabled(marketAt)&&citySupport(w,town).source[Bank]==startHex,"Road unlocks the Bank and identifies its lender");
        photo(L"borrowed-services.png");
        w.tiles[startHex+1].raid=1;render();expect(!enabled(marketAt),"A raid removes access before the next order");
        w.tiles[startHex+1].raid=0;render();click(marketAt);
        expect(city.project==Bank&&!city.has(Bank),"Borrowed service still needs local construction");
        key('T');key(VK_TAB);render();photo(L"training-locks.png");
        key(VK_F4);switchOperations(0);render();photo(L"ship-locks.png");
        key('1');expect(!city.pending[0],"Keyboard cannot bypass a shipyard requirement");
        key(VK_ESCAPE);message.clear();
        w.tiles[town+1].resource=3;sight(w);focus(town+1);photo(L"relic.png");
    }
