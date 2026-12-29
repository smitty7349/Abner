// Included inside Paint. Everything below uses the same simulation clock
// as the surface. Opening the orbital chart never stops a match.
    // Metal bars and a chevron stay distinct without color.
    void podIcon(V at,float size,bool metal,bool contested=false,bool hot=false){
        Color tint=metal?gold:green;
        if(size<5){
            box({at.x-4,at.z-4,8,8},deep);
            box({at.x-3,at.z-3,6,6},tint);
            if(metal)line(at-V{2,0},at+V{2,0},deep,1.5f);
            else for(float side:{-1.f,1.f})line(at-V{0,1},at+V{side*2,1},deep,1.5f);
            return;
        }
        float beat=r.reducedMotion?.5f:.5f+.5f*sinf(a.game.time*3);
        Color rim=contested?red:hot?white:tint;
        ring(at,size+3+beat*3,rim,1.6f,.72f-.42f*beat);
        box({at.x-size-2,at.z-size-2,2*size+4,2*size+4},deep,.96f,3);
        outline({at.x-size,at.z-size,2*size,2*size},rim,1,1.5f);
        auto point=[&](float x,float z){return at+V{x,z}*size;};
        line(point(-1,-.55f),point(1,-.55f),rim,1.5f);
        if(metal){
            line(point(-.36f,-.08f),point(.36f,-.08f),tint,size*.28f);
            line(point(-.63f,.44f),point(.63f,.44f),tint,size*.28f);
        }else{
            for(float side:{-1.f,1.f})line(point(0,-.14f),point(side*.6f,.50f),tint,size*.35f);
        }
    }
    string podReward(const SupplyPod& pod){
        if(pod.cargo==MeshCount)return "+"+num(SupplyDrops::metal)+" metal";
        return string(spec[pod.cargo].name)+"   /   "+num(drain(pod.cargo))+" P";
    }
    void surfacePods(bool mini){
        auto& g=a.game;auto& v=a.v;
        if(!g.space.drops.enabled)return;
        for(const auto& pod:g.space.drops.pods){
            if(pod.claimed)continue;
            bool metal=pod.cargo==MeshCount;
            if(mini){podIcon(v.miniPoint(pod.p),3,metal);continue;}
            V at=v.screen(pod.p,g.nav.height(pod.p));
            if(at.x<0||at.x>v.w||at.z<(openField?0:View::top)||at.z>v.h-(openField?0:View::bottom))continue;
            float size=v.podSize();
            bool hot=!a.drag&&!a.build&&!a.spacePanel.open&&!a.aimingSatellite()&&!a.aimingNuke()&&
                !a.paused&&!a.help&&!a.planner.open()&&g.winner<0&&
                (openField||!v.mini().has(a.mouse))&&dist(at,a.mouse)<=size+7;
            Color tint=pod.contested?red:metal?gold:green;
            if(hot||v.scale()>=9)field(pod.p,SupplyDrops::radius,tint);
            // No surface button here. Right-click keeps its normal move order.
            podIcon(at,size,metal,pod.contested,hot);
            if(openField&&!hot)continue;
            if(!hot&&v.scale()<10)continue;
            float width=hot?310.f:metal?115.f:188.f;
            float height=hot?(metal?52.f:72.f):24.f;
            float x=clamp(at.x-width*.5f,4.f,v.w-width-4);
            float y=at.z-size-height-8;
            if(y<(openField?4.f:View::top+30))y=at.z+size+8;
            box({x,y,width,height},deep,.96f,3);
            center({x+width*.5f,y+12},pod.contested&&!hot?"Contested":podReward(pod),14,tint,2,width-4);
            if(!hot)continue;
            center({x+width*.5f,y+34},pod.contested?"Clear the enemy from the ring to collect.":
                "Move a ground or naval unit inside to collect.",13,white,1,width-4);
            if(!metal)center({x+width*.5f,y+55},"No power or room? Get "+num(SupplyDrops::metal)+" metal instead.",13,gold,1,width-4);
        }
    }

    void spaceFields(){
        const auto& g=a.game;
        for(int side=0;side<g.players;++side){
            const auto& port=g.space.ports[side];
            if(port.shieldUntil<=g.ticks||port.shieldPost<0||port.shieldPost>=int(g.beacons.size()))continue;
            V p=g.beacons[port.shieldPost].p;
            Color c=side?teamColor(side):green;
            field(p,SpacePort::radius,c);
            if(!r.reducedMotion&&!a.v.overview())field(p,SpacePort::radius-.7f+.25f*sinf(g.time*3),c);
            V at=a.v.screen(p,g.nav.height(p));
            at.z+=min(55.f,SpacePort::radius*a.v.scale()*a.v.pitch);
            box({at.x-48,at.z-11,96,22},deep,.92f,3);
            center(at,"Aurora  "+num(ceilf((port.shieldUntil-g.ticks)*dt))+"s",13,c,2,96);
        }
    }

    void spaceMap(){
        const auto& g=a.game;
        const auto& p=g.space.ports[0];
        const auto& t=g.team[0];
        if(g.beacons.empty())return;
        const auto& ui=a.spacePanel;
        int index=clamp(ui.post,0,int(g.beacons.size())-1);
        const auto& selectedPost=g.beacons[index];
        auto letter=[](int id){return string(1,char('A'+id));};
        const float x=(a.v.w-1200)*.5f,y=(a.v.h-678)*.5f;
        const float elapsed=r.reducedMotion?0:g.time+a.acc;
        const bool active=p.ready()&&t.core;
        auto secondsLeft=[](int ticks){return num(ceilf(max(0,ticks)*dt))+"s";};
        box({0,0,a.v.w,a.v.h},deep,.80f);
        box({x,y,1200,678},panel,1,6);
        outline({x,y,1200,678},edge);
        box({x,y,1200,4},ice);
        orbitalGlyph({x+39,y+42},ice,false);
        text(x+65,y+41,"Orbital command",27,white,3,255);
        text(x+342,y+32,"METAL",11,muted,2,104);
        text(x+342,y+54,num(t.metal),17,gold,3,115);
        text(x+464,y+32,"FREE POWER",11,muted,2,116);
        text(x+464,y+54,num(t.freePower()),17,t.freePower()>=0?green:red,3,100);
        text(x+598,y+32,"CHARGE    "+num(p.charge)+" / 9",12,ice,2,162);
        for(int n=0;n<9;++n)box({x+598+n*16,y+49,13,10},n<p.charge?ice:edge);
        text(x+770,y+32,"COLLECTORS    "+num(p.collectors)+" / 3",12,muted,2,202);
        text(x+770,y+54,!active?"Offline":p.nextCharge()?"Next charge in "+secondsLeft(p.nextCharge()):"Storage full",14,
             active?green:dim,1,206);
        btn({x+974,y+23,115,38},SpaceEclipse,"Eclipse   0","Airfield and Tech Core    /    640 metal, 6 power",false,14);
        btn({x+1095,y+23,79,38},SpaceClose,"Esc");

        // The outer track rotates independently of the geography. Pins,
        // visible units and shuttle destinations use the minimap projection.
        Rect sky{x+24,y+83,730,506};
        Rect chart{x+67,y+135,644,402.5f};
        box(sky,0x050f1c);
        for(int i=0;i<290;++i){
            V dotPos{sky.x+3+float((i*761+i*i*17)%722),sky.y+4+float((i*113+i*i*29)%498)};
            ring(dotPos,i%7?.7f:1.1f,i%3?white:ice,0,.28f+.12f*(i%5));
        }
        V middle{sky.x+365,sky.y+253};
        ring(middle,346,edge,1,.6f,.665f);
        ring(middle,351,edge,1,.45f,.665f);
        dc->DrawBitmap(r.map.Get(),chart.box(),.84f);
        box(chart,0x061c31,.30f);
        outline(chart,ice,.4f);
        for(int n=1;n<8;++n){
            float tx=chart.x+n*chart.w/8;
            line({tx,chart.y},{tx,chart.y+chart.h},ice,1,.13f);
        }
        for(int n=1;n<5;++n){
            float ty=chart.y+n*chart.h/5;
            line({chart.x,ty},{chart.x+chart.w,ty},ice,1,.13f);
        }
        auto position=[&](V point){return V{chart.x+chart.w*point.x/g.nav.W,chart.y+chart.h*point.z/g.nav.H};};
        auto post=[&](int id){return position(g.beacons[id].p);};
        for(const auto& unit:g.all)if(unit.active()&&(!unit.side||unit.sight==2)){
            V loc=position(unit.p);
            ring(loc,unit.k==HQ?4.f:1.6f,teamColor(unit.side),0,.9f);
        }
        for(const auto& ship:g.all)if(ship.up()&&ship.k==Eclipse&&(!ship.side||ship.sight==2)){
            V at=position(ship.p);
            diamond(at,5,teamColor(ship.side));
            ring(at,26*chart.w/g.nav.W,teamColor(ship.side),1,.44f);
        }
        V station{middle.x,y+109};
        if(p.post>=0&&p.post<int(g.beacons.size())){
            V dest=post(p.post);
            line(station,dest,deep,4,.72f);line(station,dest,gold,1.5f,.95f);
            V shuttle=station+(dest-station)*p.progress();
            ring(shuttle,9,gold,0,.24f);diamond(shuttle,5,white);
        }
        for(int i=0;i<p.collectors;++i){
            float angle=elapsed*.17f+i*2*pi/p.collectors;
            V drone=station+V{73*cosf(angle),12*sinf(angle)};
            ring(drone,5,active?green:dim,0,.3f);diamond(drone,4,active?green:dim);
        }
        ring(station,18,deep,0);
        ring(station,18,active?ice:edge,2);
        orbitalGlyph(station,active?ice:muted,false);
        text(sky.x+18,station.z,"SURFACE   /   "+string(battlefields[int(g.nav.id)].name),13,muted,2,255);
        text(sky.x+468,station.z,"LIVE    "+duration(g.time)+"    /    "+num(p.trips)+" deliveries",13,active?green:muted,2,243,2);
        dc->PushAxisAlignedClip(chart.box(),D2D1_ANTIALIAS_MODE_ALIASED);
        for(int i=0;i<2;++i){
            const auto& pass=t.satellites[i];
            if(pass.until<=g.ticks)continue;
            V at=position(pass.p);
            float radius=satelliteSpecs[i].radius*chart.w/g.nav.W;
            Color c=i?green:violet;
            ring(at,radius,c,0,.11f);ring(at,radius,c,1.5f);
            if(!r.reducedMotion)ring(at,radius*fmodf(elapsed*.65f,1.f),c,1,.56f);
        }
        for(int s=0;s<g.players;++s){
            auto& port=g.space.ports[s];
            if(port.shieldUntil>g.ticks&&port.shieldPost>=0&&port.shieldPost<int(g.beacons.size())){
                V at=post(port.shieldPost);
                float rad=SpacePort::radius*chart.w/g.nav.W;
                ring(at,rad,s?teamColor(s):green,0,.2f);ring(at,rad,s?teamColor(s):green,2);
            }
        }
        dc->PopAxisAlignedClip();
        bool overPost=false;
        for(int i=0;i<int(g.beacons.size());++i){
            const auto& b=g.beacons[i];
            V at=position(b.p);
            Color c=teamColor(b.owner);
            Rect hit{at.x-14,at.z-14,28,28};
            if(hit.has(a.mouse))overPost=true;
            if(i==index||hit.has(a.mouse))ring(at,18,white,i==index?2.f:1.f);
            ring(at,13,deep,0);
            ring(at,13,c,1.7f);
            center(at,letter(i),15,c,3,26);
            a.buttons.push_back({hit,SpacePost+i,{}});
        }
        const auto& drops=g.space.drops;
        string podTip;
        if(drops.enabled)for(int i=0;i<int(drops.pods.size());++i){
            const auto& pod=drops.pods[i];
            if(pod.claimed)continue;
            V at=position(pod.p);
            Rect hit{at.x-12,at.z-12,24,24};
            bool hot=!overPost&&hit.has(a.mouse);
            podIcon(at,9,pod.cargo==MeshCount,pod.contested,hot);
            if(hot)podTip=podReward(pod)+(pod.contested?"    /    Contested":"")+"    /    Click to view on surface";
            a.buttons.push_back({hit,SpacePod+i,{}});
        }
        outline(sky,edge);
        string owner=selectedPost.owner<0?"Neutral":selectedPost.scoring()?playerName(selectedPost.owner):"Contested";
        text(sky.x+18,sky.y+480,"Waypoint "+letter(index)+"    /    "+owner,15,teamColor(selectedPost.owner),2,235);
        text(sky.x+259,sky.y+480,letters(int(g.beacons.size()))+" or Tab selects",14,muted,1,201);
        btn({sky.x+487,sky.y+462,225,35},SpaceFocus,"View on surface    Enter");

        const float sx=x+776;
        const char* work[]={"Dock available","Building station","Adding collector","Metal freight","Engineer shuttle","Lab supplies"};
        bool interrupted=!t.core&&p.work<HaulMetal;
        string state=interrupted?(p.work||p.ready()?"Offline. Restore Tech Core.":"Build a Tech Core on the surface."):
            p.work?work[p.work]:p.ready()?work[0]:"Ready to build your station";
        if(p.post>=0)state+="  >  "+letter(p.post);
        text(sx,y+96,state,17,interrupted?gold:white,2,350);
        if(p.work)text(sx+344,y+96,secondsLeft(p.remaining),16,gold,3,54,2);
        progressBar(sx,y+115,398,p.work?p.progress():active?1.f:0.f,interrupted?gold:ice);
        auto command=[&](int id,string title,string note,Color accent){
            int slot=id-SpaceStation;
            Rect b{sx,y+134+slot*57,398,51};
            bool hot=b.has(a.mouse);
            string why=g.space.blocked(g,0,id,index);
            bool enabled=why.empty();
            if(hot&&!enabled)note=why;
            box(b,hot?0x28475a:enabled?0x192e3d:deep,1,3);
            outline(b,hot?white:enabled?edge:0x18303f);
            box({sx+10,b.y+11,29,29},enabled?accent:edge,1,3);
            center({sx+24.5f,b.y+25.5f},num(slot+1),16,enabled?deep:white,3,28);
            text(sx+51,b.y+16,title,15,enabled||hot?white:muted,2,341);
            text(sx+51,b.y+36,note,13,enabled?accent:hot?gold:muted,1,341);
            a.buttons.push_back({b,id,{}});
        };
        command(SpaceStation,p.ready()?(active?"Station online":"Station offline"):"Build station",
                p.ready()?"1 station per commander  /  solar power":num(SpacePort::stationCost)+" metal  /  24s  /  1 collector + 3 charges",gold);
        command(SpaceCollector,"Add collector",num(SpacePort::collectorCost)+" metal  /  12s  /  +1 charge per 30s",gold);
        command(SpaceMetal,"Deliver metal","3 charges  /  10s  /  +180 metal",ice);
        command(SpaceEngineer,"Land engineer","3 charges + 90 metal  /  10s  /  1 power",ice);
        for(int i=0;i<2;++i){
            const auto& info=satelliteSpecs[i];
            const auto& pass=t.satellites[i];
            string note=num(i+2)+" charges  /  "+num(info.power)+" power  /  Tech Core II  /  "+num(info.seconds)+"s";
            if(pass.ready>g.ticks)note=pass.until>g.ticks?"Active for "+secondsLeft(pass.until-g.ticks):"Ready in "+secondsLeft(pass.ready-g.ticks);
            command(i?SpaceRepair:SpaceRecon,i?"Repair pass":"Recon pass",note,violet);
        }
        command(SpaceScience,"Lab supplies",g.career.enabled?"3 charges  /  10s  /  +4 crystal and +4 biomass":"Available in career battles",ice);
        string note="4 charges  /  25% less damage for 20s  /  radius 18";
        if(p.shieldReady>g.ticks)note=p.shieldUntil>g.ticks?"Active at "+letter(p.shieldPost)+" for "+secondsLeft(p.shieldUntil-g.ticks):
            "Ready in "+secondsLeft(p.shieldReady-g.ticks);
        command(SpaceAurora,"Aurora shield",note,green);

        box({x+24,y+603,1150,54},deep);
        text(x+42,y+(drops.enabled?619.f:630.f),"Hold a waypoint through landing to receive freight. Satellite passes can reach any post.",14,muted,1,661);
        if(drops.enabled){
            if(!podTip.empty())text(x+42,y+642,podTip,14,white,2,661);
            else{
                podIcon({x+49,y+642},7,true);
                text(x+66,y+642,"Metal",14,gold,2,65);
                podIcon({x+131,y+642},7,false);
                text(x+149,y+642,"Free unit",14,green,2,82);
                text(x+237,y+642,"9 to find a pod    /    New drops in "+duration(ceilf(drops.next(g.ticks)*dt)),14,white,1,445);
            }
        }
        string feedback=g.ticks<ui.until&&!ui.feedback.empty()?ui.feedback:
            p.last&&g.ticks-p.eventTick<8*ticksPerSecond?p.outcome():"Orders 1 to 8    /    Ctrl+O returns to battle";
        text(x+711,y+630,feedback,14,gold,2,445,2);
    }
