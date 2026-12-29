// Included from main.cpp inside namespace riven.
static bool spaceAction(App& app,int id){
    auto& panel=app.spacePanel;
    auto& g=app.game;
    int count=int(g.beacons.size());
    if(id==SpaceOpen){
        if(app.menu||app.paused||app.help||app.link.open||g.winner>=0||!count)return true;
        if(g.practice){app.notify("Orbital command is available in a live battle.");return true;}
        panel.open=true;
        panel.feedback.clear();
        app.restCamera();
        app.drag=App::None;
        app.v.targetSpan=0;
        app.buttons.clear();
        app.idleOpen=false;
        app.keysOn=app.objectiveKey=app.planner.typing=false;
        app.quickTrain=app.relocating=0;
        // Open on the friendly pad closest to the current camera, falling
        // back to the closest neutral or hostile post for satellite orders.
        float best=1e12f;
        for(int i=0;i<count;++i){
            const auto& b=g.beacons[i];
            float value=dist(b.p,app.v.center)+((b.owner==0&&b.scoring())?0:10000);
            if(value<best){panel.post=i;best=value;}
        }
        return true;
    }
    if(!panel.open)return false;
    auto& pods=g.space.drops.pods;
    if(id>=SpacePod&&id<SpacePod+8){
        int i=id-SpacePod;
        if(i>=int(pods.size())||pods[i].claimed){
            panel.feedback="Pod already claimed. Press 9 to find another.";
            panel.until=g.ticks+3*ticksPerSecond;
            return true;
        }
        app.v.focus(pods[i].p);
        app.message="Move a ground or naval unit into the ring to claim the pod.";
        app.notice=4;
        id=SpaceClose;
    }
    if(id==SpaceClose||id==SpaceFocus){
        if(id==SpaceFocus&&panel.post>=0&&panel.post<count)app.v.focus(g.beacons[panel.post].p);
        app.buttons.clear();
        app.restCamera();
        panel.open=false;
        return true;
    }
    if(id>=SpacePost&&id<SpacePost+count){
        panel.post=id-SpacePost;panel.feedback.clear();
        return true;
    }
    if(id==SpaceEclipse){
        vector<int> fields;
        for(auto& e:g.all)if(!e.side&&e.k==Field&&e.up())fields.push_back(e.id);
        auto result=g.enqueueBatch(fields,Eclipse,1);
        panel.feedback=result.added?"Eclipse queued at your airfield.":fields.empty()?"Build an airfield to launch Eclipse.":result.error;
        panel.until=g.ticks+4*ticksPerSecond;
        app.audio(result.added?1:2);
        return true;
    }
    if(id<SpaceStation||id>SpaceAurora)return false;
    panel.feedback=g.space.order(g,0,id,panel.post);
    panel.until=g.ticks+4*ticksPerSecond;
    if(panel.feedback.empty()){
        if(id==SpaceRecon||id==SpaceRepair||id==SpaceAurora){
            const char* name=id==SpaceRecon?"Recon":id==SpaceRepair?"Repair":"Aurora";
            panel.feedback=string(name)+" active at "+char('A'+panel.post)+".";
        }
        app.audio(1);
    }else app.audio(2);
    return true;
}

static bool spaceInput(App& app,int code,bool ctrl){
    if(ctrl&&code=='O'&&!app.menu&&!app.paused&&!app.help&&!app.link.open&&app.game.winner<0)
        return spaceAction(app,app.spacePanel.open?SpaceClose:SpaceOpen);
    if(!app.spacePanel.open)return false;
    int n=int(app.game.beacons.size());
    if(code==VK_ESCAPE)return spaceAction(app,SpaceClose);
    if(code=='0'||code==VK_NUMPAD0)return spaceAction(app,SpaceEclipse);
    if(code==VK_RETURN)return spaceAction(app,SpaceFocus);
    if((code=='9'||code==VK_NUMPAD9)&&app.game.space.drops.enabled){
        const auto& drops=app.game.space.drops;
        int best=-1;
        for(int i=0;i<int(drops.pods.size());++i)if(!drops.pods[i].claimed&&
            (best<0||sq(drops.pods[i].p-app.v.center)<sq(drops.pods[best].p-app.v.center)))best=i;
        if(best>=0)return spaceAction(app,SpacePod+best);
        app.spacePanel.feedback="No pods left. Next drop in "+std::to_string(int(ceilf(drops.next(app.game.ticks)*dt)))+"s.";
        app.spacePanel.until=app.game.ticks+3*ticksPerSecond;
        return true;
    }
    if(n&&(code==VK_TAB||code==VK_RIGHT||code==VK_LEFT))
        return spaceAction(app,SpacePost+(app.spacePanel.post+n+(code==VK_LEFT?-1:1))%n);
    if(code>='A'&&code<'A'+n)return spaceAction(app,SpacePost+code-'A');
    if(code>=VK_NUMPAD1&&code<=VK_NUMPAD8)code=code-VK_NUMPAD1+'1';
    if(code>='1'&&code<='8')return spaceAction(app,SpaceStation+code-'1');
    return true;
}
