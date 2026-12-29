{
        start(w,51703,0,2,1,false,1);enter();
        const int baseHex=w.home(0),fortHex=baseHex+1;
        auto& fort=w.tiles[fortHex];fort.owner=1;fort.pop=3;fort.army=0;fort.district=-1;fort.name=5;
        fort.built=buildingBit(Fort)|buildingBit(Bastion);
        mouse={-100,-100};focus(baseHex);engage(fortHex);
        expect(panel==Conflict,"Defenseless Bastion opens the siege order");
        photo(L"siege.png");
        click({345,451});
        expect(panel==None&&selection==baseHex&&fort.owner==1&&fort.wallHit&&wallLayers(fort)==1&&
               !deployable(w.tiles[baseHex]),"Siege spends moves without advancing");
        start(w,921,0,2,1,false,1);w.round=25;
        w.civ[1].focus=Domination;w.civ[1].officers=true;
        w.civ[1].tech=(1<<Writing)|(1<<Tools)|(1<<Steel);
        const int border=w.home(1)+1;
        auto& out=w.tiles[border];out.owner=0;out.district=-1;out.pop=2;out.army=0;out.terrain=0;out.name=5;
        out.built=buildingBit(Fort)|buildingBit(Bastion)|buildingBit(Citadel);
        w.tiles[w.home(1)].army=armyLimit(w,1);
        enter();endTurn();
        expect(panel==Incoming&&selection==border,"Rival starts siege against a walled empty city");
        photo(L"siege-defense.png");
        int budgetBefore=w.civ[0].money;
        key('B');expect(panel==Incoming&&!out.army&&budgetBefore==w.civ[0].money,"No militia charge behind intact walls");
        for(int count=0;panel==Incoming&&count<100;++count)key('D');
        expect(w.active==0&&out.owner==0&&out.wallHit&&wallLayers(out)==2,"City survives the rival turn and can reinforce");
        focus(border);message.clear();mouse={-100,-100};photo(L"siege-held.png");
        auto& capitalTile=w.tiles[baseHex];capitalTile.project=Farm;capitalTile.works=9;
        key('C');render();click({1105,232});mouse={-100,-100};
        expect(panel==Cities&&w.civ[0].mobilized&&activeProject(w,capitalTile)!=Farm,"Cities button mobilizes every city");
        photo(L"war-mode.png");
        key(VK_ESCAPE);focus(baseHex);key('B');photo(L"war-queue.png");
        key(VK_F6);expect(!w.civ[0].mobilized&&capitalTile.works==9&&capitalTile.project==Farm,"F6 resumes paused production");
        key(VK_ESCAPE);key(VK_F6);key(VK_F5);key(VK_F6);key(VK_F9);
        expect(w.civ[0].mobilized&&w.tiles[border].wallHit&&w.tiles[border].wallLoss==1,"Archive restores siege and War mode");
        message.clear();key(VK_F1);render();click({320,779});
        expect(panel==Guide&&guide==16,"Open Walls and War mode in the field guide");
        photo(L"siege-guide.png");key(VK_ESCAPE);
    }
