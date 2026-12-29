// Use the six hover-raiders from the formation check. The view transform
// must stay fixed when the HUD changes, even in the middle of a move.
{
    auto squad=selected;
    auto hasButton=[&](int id){
        return std::any_of(buttons.begin(),buttons.end(),[&](const Hot& b){return b.id==id;});
    };
    auto anchor=v.center;
    auto ordersBefore=first()->orders.front().p;
    mouse={41,111};notice=0;
    record="build/group-field.bmp";draw();
    ensure(clearField()&&buttons.size()==2&&hasButton(GroupPanels)&&hasButton(MapView));
    click(GroupPanels);draw();
    ensure(!clearField()&&hasButton(IdlePanel)&&hasButton(QueueMode)&&hasButton(GroupPanels));
    ensure(dist(anchor,v.center)<.001f&&dist(first()->orders.front().p,ordersBefore)<.001f);
    commandKey('3',true,false);key('3');draw();
    ensure(clearField()&&selected==squad);
    key(VK_END);draw();ensure(hasButton(IdlePanel));
    key(VK_END);draw();ensure(!hasButton(IdlePanel));
    // Both shortcuts are usable without clicking through to the terrain.
    key(VK_F12);key(VK_TAB);key(VK_RETURN);draw();
    ensure(!keysOn&&!clearField()&&hasButton(IdlePanel));
    click(GroupPanels);draw();ensure(clearField());
    click(MapView);draw();ensure(v.overview()&&selected==squad);
    key('M');ensure(!v.overview()&&selected==squad);

    for(int width:{960,1440}){
        r.resize(width,width==960?624:850,v);
        v.span=34;v.focus({49,94});anchor=v.center;
        mouse={};notice=0;
        if(width==960)record="build/group-small.bmp";
        draw();
        // Former score, left tools, right support, minimap, production and
        // the new shortcut strip all accept a right-click in world space.
        for(V pt:{V{v.w*.5f,29},V{73,128},V{v.w-80,128},V{94,v.h-72},V{v.w-110,v.h-58},V{v.w*.5f+80,v.h-32}}){
            mouse=pt;
            V ground=v.world(pt);
            mouseDown(2,false);ensure(drag==RightPress);mouseUp(2);
            ensure(dist(ping,ground)<.01f&&selected==squad&&clearField());
            auto destination=first()->orders.front().p;
            mouseDown(2,false);mouse.x+=60;mouseUp(2);
            ensure(v.center.x<anchor.x-.5f&&dist(first()->orders.front().p,destination)<.01f);
            v.focus(anchor);mouse=pt;zoom(.84f);
            ensure(dist(v.wheelPixel,pt)<.01f);v.targetSpan=0;
            mouseDown(2,false,true);ensure(drag==Formation);
            mouse={v.w*.55f,v.h*.48f};mouseUp(2);
            ensure(dist(v.center,anchor)<.01f&&dist(ping,v.world(mouse))<.01f);
        }
        mouse={90,v.h-53};mouseDown(3,false);ensure(drag==Panning);mouseUp(3);
        // Frame the squad without the walking HQ to its west.
        v.focus({46,99});mouseDown(1,false);ensure(drag==Selecting);
        mouse={v.w-12,12};mouseUp(1);draw();
        ensure(selected==squad&&clearField());
        key(VK_END);draw();mouse={90,v.h-53};mouseDown(1,false);
        ensure(drag==Minimap);mouseUp(1);
        key(VK_END);draw();
    }
    // Select a raider where the minimap will reappear. The second click
    // must still select all raiders, even after redrawing the full HUD.
    auto* lead=first();
    float height=game.nav.height(lead->p)+airY(lead->k)+lead->type().size*.53f;
    V underMap{96,v.h-70};
    V delta=v.screen(lead->p,height)-underMap;
    v.center+=(v.right*delta.x+perp(v.right)*(delta.z/v.pitch))/v.scale();
    v.adjust();mouse=v.screen(lead->p,height);anchor=v.center;
    ensure(v.mini().has(mouse)&&pick(mouse,true)==lead);
    mouseDown(1,false);mouseUp(1);draw();
    ensure(selected.size()==1&&first()==lead&&!clearField());
    mouseDown(1,true);mouseUp(1);draw();
    ensure(selected==squad&&clearField()&&dist(v.center,anchor)<.001f);
    bool previousEdge=edgePan;edgePan=true;waitForMotion=false;
    mouse={27,v.h-23};V drive=pointerPan(.25f,true);
    ensure(drive.x<0&&drive.z>0);
    edgePan=previousEdge;restCamera();
    selected.resize(1);draw();ensure(!clearField()&&hasButton(IdlePanel));
    selected=squad;draw();ensure(clearField());
    key(VK_SPACE);draw();ensure(paused&&!hasButton(GroupPanels));
    key(VK_SPACE);draw();ensure(!paused&&clearField());
    log<<"Passed group HUD, selection, zoom, pan, map, keyboard and edge-to-edge orders at two window sizes.\n";
}
