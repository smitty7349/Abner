void orbitMarker(bool mini){
        auto& g=a.game;auto& v=a.v;auto& o=g.orbit;
        int target=o.site(g);
        if(target<0)return;
        V p=g.beacons[target].p;
        bool active=o.active(g.ticks);
        Color c=o.owner>=0?teamColor(o.owner):active?gold:violet;
        if(mini){ring(v.miniPoint(p),11,c,1.7f);return;}
        V b=v.screen(p,g.nav.height(p)+.1f);
        if(b.x<0||b.x>v.w||b.z<(openField?0:View::top)||b.z>v.h-(openField?0:115))return;
        float phase=a.prefs.reduced?.7f:(g.time+a.acc)*.79f;
        V axis={cosf(phase),sinf(phase)*.55f};
        V sat=b+axis*45.f-V{0,43};
        for(int i=0;i<10;++i){
            float angle=phase-.075f*i;
            V d{cosf(angle)*45,sinf(angle)*24.75f};
            ring(b+d-V{0,43},1.6f,c,0,1-i*.09f);
        }
        ring(sat,14,deep,0,.87f);
        orbitalGlyph(sat,c,false);
        if(active&&o.owner<0){
            box({b.x-29,b.z+20,58,5},deep,.96f);
            box({b.x-28,b.z+21,56.f*o.progress/Orbit::goal,3},o.link<0?gold:teamColor(o.link));
        }
    }
    float orbitPanel(float y){
        auto& g=a.game;auto& o=g.orbit;int site=o.site(g);
        if(site<0)return y;
        float x=a.v.w-328;
        int phase=o.phase(g.ticks);
        bool active=o.active(g.ticks);
        int time=active?Orbit::window-phase:phase<0?-phase:Orbit::cycle-phase;
        string status=o.owner>=0?playerName(o.owner)+" claimed":active?"Live":"Arrives";
        Color c=o.owner>=0?teamColor(o.owner):active?gold:violet;
        Rect focus{x,y,196,49},cargo{x+200,y,112,49};
        box(focus,focus.has(a.mouse)?0x204055:deep,.96f,3);
        orbitalGlyph({x+19,y+23},c,false);
        text(x+37,y+14,"Orbit    /    "+string(1,char('A'+site)),14,c,2,153);
        if(o.link>=0&&o.owner<0)status=playerName(o.link)+"   "+num(floorf(o.progress*dt))+"/12s";
        text(x+37,y+33,status+"    "+duration(ceilf(time*dt)),13,white,1,155);
        a.buttons.push_back({focus,OrbitFocus,"View orbital post. Keep a scoring unit there for 12 seconds during the 45-second pass."});
        btn(cargo,OrbitCargo,o.science?"4 C  +  4 Bio":"180 metal","Click to switch your next reward between metal and supplies.",false,14);
        if(o.link>=0)box({x,y+46,196.f*o.progress/Orbit::goal,3},teamColor(o.link));
        return y+55;
    }
    void fieldTools(){
        auto& g=a.game;auto& v=a.v;
        auto* selected=a.first();
        for(auto& e:g.all)if(e.k==Sub&&e.up()&&(!e.side||g.seen(e,0)==2)){
            bool active=surging(e,g.ticks);
            if(!active&&(e.side||!a.chosen(e.id)||v.overview()))continue;
            Color color=active?(e.side?teamColor(e.side):green):ice;
            field(e.p,tideRadius,color);
            if(active&&!a.prefs.reduced){
                float phase=fmodf((g.time+a.acc)*.69f,1.f);
                field(e.p,tideRadius*phase,color);
            }
        }
        if(!a.relocating||!selected||selected->id!=a.relocating)return;
        field(selected->p,relocateRange,gold);
        V p=v.world(a.mouse);
        string error=g.relocate(*selected,p,false);
        bool inside=a.mouse.z>=View::top&&a.mouse.z<=v.h-117&&!v.mini().has(a.mouse);
        Color color=error.empty()?green:red;
        if(inside&&p.x>=0&&p.z>=0&&p.x<g.nav.W&&p.z<g.nav.H){
            V end=v.screen(p,g.nav.height(p));
            line(v.screen(selected->p,g.nav.height(selected->p)),end,color,1.8f,.9f);
            cross(end,7,color);
            if(selected->mobile())field(p,selected->type().size,color);
            else{
                V ext=footprint(selected->k);
                V last{};
                for(int i=0;i<=4;++i){
                    V at=p+V{(i==1||i==2)?ext.x:-ext.x,((i&3)>=2)?ext.z:-ext.z};
                    V next=v.screen(at,g.nav.height(at)+.1f);
                    if(i)line(last,next,color,2);
                    last=next;
                }
            }
        }
        float x=v.w*.5f-219,y=v.h-252;
        box({x,y,438,72},deep,.98f,3);outline({x,y,438,72},gold);
        center({x+219,y+20},"Relocate    /    "+std::to_string(relocateCost(*selected))+" metal    /    Range 16    /    Esc cancels",15,gold,2,422);
        center({x+219,y+48},!inside?"Choose a destination":error.empty()?"Click to relocate":error,15,inside?color:white,2,422);
    }
