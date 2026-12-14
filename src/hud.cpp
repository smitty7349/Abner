#include "app.h"
#include <cstdio>
namespace riven {
using Color=unsigned;
constexpr Color white=0xf0f6fb, muted=0xadc4ce, dim=0x7994a5, panel=0x0c1c28, deep=0x07121d,
    edge=0x355065,ice=0x55deff,red=0xff765a,gold=0xffc34e,green=0x7de7ae;
static Color teamColor(int s){return s<0?gold:s==0?ice:s==1?red:s==2?0xce92ff:0xa3e76b;}
static string num(float n){return std::to_string((int)n);}
static string decimal(float n){
    char buffer[32];sprintf_s(buffer,"%.2f",n);
    string result=buffer;
    while(result.back()=='0')result.pop_back();
    if(result.back()=='.')result.pop_back();
    return result;
}
static string mineHint(const Game& g){
    return "On ore only  /  +"+decimal(4*g.rate())+" land or +"+decimal(6*g.rate())+" offshore";
}
static string duration(float t){
    char text[32];sprintf_s(text,"%02d:%02d",int(t)/60,int(t)%60);return text;
}
struct Paint {
    App& a;
    Renderer& r;
    ID2D1RenderTarget* dc;
    ID2D1SolidColorBrush* brush(Color c,float alpha=1){
        r.ink->SetColor(D2D1::ColorF(c,alpha));return r.ink.Get();
    }
    void box(Rect b,Color c,float alpha=1,float rad=0){
        dc->FillRoundedRectangle(D2D1::RoundedRect(b.box(),rad,rad),brush(c,alpha));
    }
    void outline(Rect b,Color c,float alpha=1,float width=1){
        dc->DrawRectangle(b.box(),brush(c,alpha),width);
    }
    void line(V p,V q,Color c,float thick=1,float alpha=1){
        dc->DrawLine({p.x,p.z},{q.x,q.z},brush(c,alpha),thick);
    }
    void ring(V p,float rad,Color c,float thick=1,float alpha=1,float squash=1){
        D2D1_ELLIPSE el{{p.x,p.z},rad,rad*squash};
        if(!thick)dc->FillEllipse(el,brush(c,alpha));else dc->DrawEllipse(el,brush(c,alpha),thick);
    }
    void diamond(V p,float rad,Color color,float alpha=1){
        V h{rad,0},v{0,rad};
        line(p-h,p-v,color,2,alpha);line(p-v,p+h,color,2,alpha);
        line(p+h,p+v,color,2,alpha);line(p+v,p-h,color,2,alpha);
    }
    void cross(V p,float size,Color c){
        V x{size,0},y{0,size};
        line(p-x,p+x,deep,5);line(p-y,p+y,deep,5);
        line(p-x,p+x,c,2.5f);line(p-y,p+y,c,2.5f);
    }
    void field(V p,float radius,Color c){
        if(radius<=0)return;
        auto& v=a.v;
        auto point=[&](int j){
            V at=p+unit(j*pi/32)*radius;
            return v.screen(at,v.area.height(at)+.09f);
        };
        for(int i=0;i<64;++i){
            V a0=point(i),b=point(i+1);
            line(a0,b,deep,3,.58f);line(a0,b,c,1.5f,.95f);
        }
    }
    void text(float x,float y,const string& str,int size=14,Color c=white,int weight=1,float w=650,int align=0){
        int id=size*100+weight*10+align;
        auto& fmt=r.styles[id];
        if(!fmt){
            auto face=weight==3?L"Bahnschrift":weight==4?L"Consolas":L"Segoe UI";
            check(r.fonts->CreateTextFormat(face,nullptr,weight==0||weight==4?DWRITE_FONT_WEIGHT_NORMAL:
                weight==1?DWRITE_FONT_WEIGHT_SEMI_BOLD:DWRITE_FONT_WEIGHT_BOLD,DWRITE_FONT_STYLE_NORMAL,
                DWRITE_FONT_STRETCH_NORMAL,float(size),L"en-us",&fmt));
            fmt->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
            fmt->SetTextAlignment(align==1?DWRITE_TEXT_ALIGNMENT_CENTER:align==2?DWRITE_TEXT_ALIGNMENT_TRAILING:DWRITE_TEXT_ALIGNMENT_LEADING);
            fmt->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        }
        wchar_t buf[512];int n=MultiByteToWideChar(CP_UTF8,0,str.c_str(),-1,buf,512);
        if(n>1)dc->DrawText(buf,n-1,fmt.Get(),D2D1::RectF(x,y-size,x+w,y+size),brush(c),D2D1_DRAW_TEXT_OPTIONS_CLIP);
    }
    void center(V p,const string& str,int size,Color c=white,int weight=1,float width=200){
        text(p.x-width/2,p.z,str,size,c,weight,width,1);
    }
    void btn(Rect b,int id,const string& caption,const string& hint="",bool on=false,int size=14){
        bool hot=b.has(a.mouse);
        box(b,on?(hot?0xffd577:gold):hot?0x28475a:0x192e3d,1,3);
        if(!on)outline(b,hot?ice:edge,.95f);
        center({b.x+b.w/2,b.y+b.h/2},caption,size,on?deep:white,2,b.w-4);
        a.buttons.push_back({b,id,hint});
    }
    void mark(V c,float sz,Color color){
        auto at=[&](float x,float y){return c+V{x,y}*sz;};
        line(at(-.85f,.62f),at(0,-.83f),color,sz*.31f);
        line(at(0,-.83f),at(.85f,.62f),color,sz*.31f);
        line(at(-.37f,.64f),at(.37f,.64f),color,sz*.26f);
        line(at(-.23f,.25f),at(.23f,.25f),color,sz*.21f);
    }
    void pennant(V p,float size,Color color){
        ring(p,size,deep,0,.95f);
        ring(p,size,color,1.5f);
        line(p+V{-.35f,-.58f}*size,p+V{-.35f,.59f}*size,white,max(1.f,size*.1f));
        box({p.x-.32f*size,p.z-.53f*size,.85f*size,.61f*size},color);
    }
    void deploymentMap(Rect b){
        auto& g=a.game;
        auto point=[&](V p){return V{b.x+b.w*p.x/g.nav.W,b.y+b.h*p.z/g.nav.H};};
        dc->DrawBitmap(r.map.Get(),b.box());
        for(auto& seam:g.seams)ring(point(seam),2,gold,0);
        for(auto& relay:g.beacons){
            auto at=point(relay.p);
            ring(at,7,deep,0);diamond(at,5,gold);
        }
        for(int side=0;side<g.players;++side){
            auto at=point(g.nav.home(side));
            ring(at,9,deep,0);mark(at,7,teamColor(side));
            if(g.mode==MatchMode::Flags)pennant(point(g.flags[side].home),7,teamColor(side));
        }
        if(g.mode==MatchMode::Hill)ring(point(g.beacons[2].p),12,white,2);
        outline(b,muted,.45f);
    }
    void menu(){
        auto& g=a.game;
        float h=a.v.h,w=a.v.w,x=56,y=h*.5f-333;
        box({0,0,w,h},deep,.06f);
        dc->SetAntialiasMode(D2D1_ANTIALIAS_MODE_ALIASED);
        for(int i=0;i<240;++i){
            float u=i/240.f;
            box({w*u,0,w/240.f,h},deep,.97f*clamp((.63f-u)*3.2f,0.f,1.f));
        }
        dc->SetAntialiasMode(D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
        auto choice=[&](int i,int n,float top,int id,string label,bool active){
            float cell=456.f/n;
            Rect b{x+cell*i,top,cell-8,id>=MapChoice&&id<MapChoice+5?32.f:42.f};
            box(b,active?0x173e51:b.has(a.mouse)?0x28475a:panel,.98f,2);
            outline(b,active?ice:b.has(a.mouse)?white:edge,.95f);
            if(active)box({b.x+1,b.y+1,3,b.h-2},ice);
            center({b.x+b.w/2,b.y+b.h*.5f},label,15,active?ice:white,2,b.w-6);
            a.buttons.push_back({b,id,""});
        };
        box({x,y,32,3},gold);
        text(x+45,y+1,g.nav.frontier()?"F R O N T I E R     /     20 MIN":"S K I R M I S H     /     1   V   1",12,white,2);
        mark({x+31,y+57},31,gold);
        text(x+80,y+56,"ABNER",68,white,3);
        text(x,y+106,"Choose a battlefield. The two largest maps unlock Frontier.",15,white);
        text(x,y+131,"BATTLEFIELD",12,muted,2);
        for(int i=0;i<5;++i)choice(i<3?i:i-3,i<3?3:2,y+(i<3?145:183),MapChoice+i,Landscape(MapId(i)).name(),int(g.nav.id)==i);
        const char* routes[]={"Island center, shallow crossing and two paths around the bay.",
            "Narrow sea lanes, high ridges and three reef crossings.",
            "Long supply routes, winding fjords and snow-covered ridges.",
            "Dry canyons and raised roads wind around a salt lake.",
            "Branching waterways divide marshes and wooded banks."};
        text(x,y+230,routes[int(g.nav.id)],14,muted,0,480);
        text(x,y+253,"AI DIFFICULTY",12,muted,2);
        const char* levels[]={"A slower opening and smaller waves give you time to build.",
            "Steady expansion and regular pressure on the beacons.",
            "Faster reactions, extra builders and coordinated expansion."};
        for(int i=0;i<3;++i)choice(i,3,y+268,Level+i,levelName(Difficulty(i)),int(g.difficulty)==i);
        text(x,y+331,levels[int(g.difficulty)],14,muted,0,480);
        if(g.nav.frontier()){
            text(x,y+357,"FRONTIER     /     FREE FOR ALL     /     20 MIN",12,gold,2);
            text(x,y+383,"Hold abandoned bases to score one point per second each.",15,white,1);
            text(x,y+405,"Highest score wins. All HQs recover throughout the match.",14,muted);
            const char* counts[]={"You + 1 AI","You + 2 AI","You + 3 AI"};
            for(int i=0;i<3;++i)choice(i,3,y+422,PlayerCount+i,counts[i],g.players==i+2);
            text(x,y+482,"Income, production and capture run at 65% of Classic speed.",14,muted);
        }else{
            text(x,y+357,"MATCH TYPE",12,muted,2);
            choice(0,3,y+374,Mode,"Classic",g.mode==MatchMode::Classic);
            choice(1,3,y+374,Mode+20,"Blitz",g.blitz());
            choice(2,3,y+374,SiegeMode,"HQ Siege",g.mode==MatchMode::Siege);
            choice(0,2,y+422,FlagMode,"Capture the Flag",g.mode==MatchMode::Flags);
            choice(1,2,y+422,HillMode,"King of the Hill",g.mode==MatchMode::Hill);
            const char* rules[]={
                "Drain 500 points with beacons or destroy the rival HQ after 10:00.",
                "Double income and build speed. Highest score wins at 10:00.",
                "Bring their flag to yours. Most returns in 10 minutes wins.",
                "Hold island beacon C the longest in 10 minutes. Use hover units.",
                "Destroy their HQ after 10:00 or have more HQ health at 15:00."};
            text(x,y+482,rules[int(g.mode)],14,muted,0,480);
        }
        text(x,y+506,"STARTING HQ     /     ALL SIDES",12,muted,2);
        choice(0,2,y+521,Headquarters,"Walking Command Mech",!g.stationary);
        choice(1,2,y+521,FixedHQ,"Fixed Command Center",g.stationary);
        text(x,y+575,g.stationary?"Train a Hover Engineer first to build your base.":
            "The mech can build immediately and train engineers.",14,muted,0,480);
        btn({x,y+588,448,54},Start,"DEPLOY     /     "+string(g.nav.name()),"",true,18);
        btn({x,y+652,230,42},Practice,"Learn to play    /    Practice");
        box({x,y+653,3,40},ice);
        btn({x+240,y+652,116,42},Help,"Controls");
        btn({x+366,y+652,82,42},Exit,"Exit");
        float left=w-332,bottom=h-26;
        box({left,bottom-226,304,226},deep,.94f,3);
        text(left+16,bottom-204,g.nav.name(),17,white,2);
        string size=std::to_string(g.nav.W)+" x "+std::to_string(g.nav.H);
        text(left+154,bottom-204,size,14,ice,4,134,2);
        deploymentMap({left+16,bottom-186,272,170});
    }
    void battlefield(){
        auto& g=a.game;auto& v=a.v;
        float k=v.scale(),pitch=v.pitch;
        auto ground=[&](V p){return v.screen(p,g.nav.height(p));};
        for(auto p:g.seams){
            bool open=true;for(auto& e:g.all)if(e.k==Mine&&dist(e.p,p)<1)open=false;
            if(open){
                V q=ground(p);
                ring(q,k*1.69f,gold,1.6f,.86f,pitch);
                if(k<13||a.ghost==Mine){
                    ring(q,7,deep,0,.87f);diamond(q,5,gold);
                    if(a.ghost==Mine&&k>11){
                        if(q.x<0||q.x>v.w)continue;
                        float x=clamp(q.x,61.f,v.w-61);
                        bool sea=g.nav.coast(p)<0;
                        box({x-58,q.z-38,116,22},deep,.94f,2);
                        center({x,q.z-27},"+"+decimal((sea?6:4)*g.rate())+(sea?" /s offshore":" /s on land"),12,gold,2);
                    }
                }
            }
        }
        for(int i=0;i<5;++i){
            auto& b=g.beacons[i];V q=ground(b.p);
            Color c=b.contested?white:teamColor(b.owner);
            float radius=k*Beacon::radius;
            ring(q,radius,c,0,.056f,pitch);
            ring(q,radius,deep,3,.3f,pitch);ring(q,radius,c,1.5f,.92f,pitch);
            V m=v.beaconLabel(b.p);
            ring(m,15,deep,0,.93f);ring(m,15,c,2);
            if(g.mode==MatchMode::Hill&&i==2&&!g.practice){
                ring(q,radius+5,white,2,.9f,pitch);ring(m,20,white,2);
            }
            center(m,string(1,char('A'+i)),15,c,2);
            if(b.contested||(fabsf(b.claim)<.9999f&&fabsf(b.claim)>.001f)||dist(m,a.mouse)<17){
                float y=m.z-33;
                box({m.x-55,y-13,110,29},deep,.95f,3);
                if(g.nav.frontier()){
                    float step=104.f/g.players;
                    for(int s=0;s<g.players;++s)
                        center({m.x-52+step*(s+.5f),y-1},std::to_string(b.weight[s]),14,teamColor(s),2,step);
                    box({m.x-50,y+10,100,3},edge);
                    box({m.x-50,y+10,100*b.claim,3},teamColor(b.claimant));
                    continue;
                }
                center({m.x-35,y-1},std::to_string(b.weight[0]),14,ice,2,35);
                center({m.x+35,y-1},std::to_string(b.weight[1]),14,red,2,35);
                center({m.x,y-1},!b.balance()?"=":b.balance()>0?">":"<",14,white,2,24);
                box({m.x-50,y+10,100,3},edge);
                box({m.x-max(0.f,b.claim)*50,y+10,50*fabsf(b.claim),3},b.claim>0?ice:red);
                box({m.x-1,y+9,2,5},white);
            }
        }
        Entity* under=a.hover?g.get(a.hover):nullptr;
        for(auto& e:g.all)if(e.active()&&(!e.side||e.sight)){
            V q=ground(e.p),markAt=q-V{0,airY(e.k)*v.up*k};
            if(e.sight==1&&e.side){diamond(markAt,6,teamColor(e.side));continue;}
            bool selected=a.chosen(e.id);
            Color c=teamColor(e.side);
            if(e.up()&&(selected||&e==under)){
                field(e.p,shieldRadius(e.k),c);
                field(e.p,repairRadius(e.k),green);
            }
            if(e.absorbed>0&&k>6){
                float pulse=e.absorbed/.44f;
                ring(markAt,max(7.f,(e.type().size+1.25f-pulse*.72f)*k),c,3,pulse*.95f,pitch);
            }
            if(e.repairFlash>0&&k>=8)
                cross(markAt+V{max(12.f,k*e.type().size),-17-8*fmodf(a.clock,1)},6,green);
            if(e.up()&&shieldMax(e.k)>0&&(selected||&e==under||k>7)){
                float x=markAt.x,y=markAt.z+max(17.f,(e.type().size+.64f)*k*pitch);
                box({x-25,y-2,50,7},deep);
                box({x-24,y,48*e.shield/shieldMax(e.k),3},e.shieldDelay?gold:c);
            }
            if(selected||&e==under){
                if(e.plane())line(q,markAt,c,1,.7f);
                ring(q,max(6.f,(e.type().size+.32f)*k),deep,3.4f,.45f,pitch);
                ring(q,max(6.f,(e.type().size+.32f)*k),selected?ice:white,2,.98f,pitch);
                if(selected&&a.selected.size()<=12){
                    V last=markAt;
                    int step=0;
                    auto trail=[&](const Order& o){
                        V next=ground(o.p);
                        line(last,next,o.patrol?gold:ice,1.45f,.85f);
                        if(a.selected.size()==1&&e.orders.size()>1&&step<5){
                            ring(next,10,deep,0,.96f);
                            ring(next,10,ice,1.4f);
                            center(next,std::to_string(++step),12,white,2);
                        }else ring(next,4,white,1.4f,.91f);
                        last=next;
                    };
                    for(auto& o:e.orders)trail(o);
                    for(auto& o:e.rally)trail(o);
                }
            }
            if(e.moving&&(e.type().domain==Sea||e.k==Raider||e.k==Engineer)){
                V rear{-sinf(e.face),cosf(e.face)};
                for(float offset:{-.58f,.58f}){
                    V p=e.p+rear*e.type().size+perp(rear)*offset;
                    for(int j=0;j<6;++j){
                        float t=fmodf(a.clock*2.2f+j*.17f,1.f);
                        V wake=p+(rear+perp(rear)*offset*.42f)*(t*3.1f);
                        ring(ground(wake),(.15f+t*.16f)*k,g.nav.coast(wake)<0?0x9ef7ff:0xfad7a2,0,.43f*(1-t),pitch);
                    }
                }
            }
            if(k<10.4f||v.overview()){
                float sz=e.k==HQ?9.f:5.f;
                ring(markAt,sz+2,deep,0,.93f);
                if(e.plane())diamond(markAt,sz,c);
                else if(e.k==HQ)mark(markAt,sz*.8f,c);
                else if(shieldMax(e.k)){
                    ring(markAt,4,c,1.6f);
                    if(e.k==ShieldHub)ring(markAt,1.5f,white,0);
                }else if(e.k==Depot)cross(markAt,4,green);
                else if(e.k==Power){
                    line(markAt-V{4,4},markAt+V{4,4},c,2);
                    line(markAt-V{4,-4},markAt+V{4,-4},c,2);
                    ring(markAt,2.6f,white,0);
                }else if(e.k==Core){
                    ring(markAt,5,c,2);
                    diamond(markAt,2,white);
                }else if(e.k>=Factory&&e.k<=Field){
                    line(markAt+V{-4,4},markAt+V{-4,-4},c,2);
                    line(markAt+V{-5,-4},markAt+V{5,-4},c,2);
                    line(markAt+V{4,-4},markAt+V{4,4},c,2);
                }else if(!e.mobile())box({markAt.x-sz*.7f,markAt.z-sz*.7f,sz*1.4f,sz*1.4f},c);
                else if(e.type().domain==Sea)ring(markAt,sz*.78f,c,2);
                else ring(markAt,sz*.72f,c,0);
            }
            if(producer(e.k)&&!e.queue.empty()){
                float width=clamp(3.8f*k,14.f,60.f);
                float y=markAt.z+max(9.f,(e.type().size+.6f)*pitch*k);
                float done=max(0.f,e.built)/spec[e.queue.front()].seconds;
                box({q.x-width*.5f-1,y-1,width+2,5},deep);
                if(g.producing(e))box({q.x-width*.5f,y,max(3.f,done*width),3},gold);
                else box({q.x-width*.5f,y,width,3},red);
            }
            if((selected||e.hp<e.type().hp*.98f||e.progress<1||&e==under||e.k==HQ)&&k>=8){
                float size=clamp(e.type().size*k*1.6f,22.f,78.f);
                float y=markAt.z-max(12.f,(e.k==HQ?5.6f:e.type().size+1.25f)*v.up*k+5);
                box({q.x-size/2-1,y-1,size+2,5},deep,.94f);
                box({q.x-size/2,y,size*(e.progress<1?e.progress:e.hp/e.type().hp),3},e.progress<1?gold:c);
                if(e.k==HQ){
                    float half=e.reboot?61.f:24.f;
                    box({q.x-half,y-20,half*2,18},deep,.88f);
                    center({q.x,y-11},e.reboot?"Reboot   "+num(ceilf(e.reboot))+"s":"HQ",12,e.reboot?gold:c,2);
                }
            }
        }
        if(g.mode==MatchMode::Flags&&!g.practice)for(int i:{0,1}){
            auto& f=g.flags[i];
            V pos=v.flagLabel(f.p);
            ring(ground(f.home),k*Flag::radius,teamColor(i),2,.91f,pitch);
            line(ground(f.p),pos,deep,4);
            line(ground(f.p),pos,teamColor(i),2);
            pennant(pos,16,teamColor(i));
            if(f.dropped||f.carrier){
                box({pos.x-43,pos.z-42,86,21},deep,.95f,2);
                string label=f.dropped?num(ceilf((f.returnTick-g.ticks)*dt))+"s":i?"BRING HOME":"STOLEN";
                center({pos.x,pos.z-32},label,12,f.dropped?gold:teamColor(!i),2);
            }
        }
        for(auto& f:g.fx){
            V p=v.screen(f.a,g.nav.height(f.a)+f.y1);
            float t=f.time/f.ttl;
            if(f.burst){
                ring(p,k*f.y2*(1-t)*1.76f,gold,3,t);
                ring(p,k*f.y2*(1-t+.14f),red,0,t*.7f);
                for(int i=0;i<8;++i)line(p+unit(i*2.4f)*(k*(1-t)),p+unit(i*2.4f)*(k*(1-t)*f.y2*2.16f),gold,2,t);
            }else{
                V b=v.screen(f.b,g.nav.height(f.b)+f.y2);
                line(p,b,teamColor(f.side),3,t*.55f);
                line(p*t+b*(1-t),b,white,1.6f,t);ring(b,4,gold,0,t);
            }
        }
        if(v.span<120)for(auto& pickup:g.pickups){
            float left=pickup.until-g.time;
            V p=ground(pickup.p)-V{0,34+min(60.f,2.2f*k)+22*(1.5f-left)};
            box({p.x-43,p.z-12,86,24},deep,.92f,3);
            center(p,"+"+std::to_string(pickup.amount)+" metal",14,gold,2);
        }
        if(a.pingTime>0)ring(ground(a.ping),8+a.pingTime*24,ice,2,1,pitch);
        if(a.drag==1){
            Rect b{min(a.down.x,a.mouse.x),min(a.down.z,a.mouse.z),fabsf(a.mouse.x-a.down.x),fabsf(a.mouse.z-a.down.z)};
            box(b,ice,.13f);outline(b,ice);
        }
        if(a.drag==2&&a.selected.size()>1&&dist(a.down,a.mouse)>10){
            line(a.down,a.mouse,gold,2);
            int n=max(1,int(a.selected.size()));
            for(int i=0;i<n;++i)ring(a.down+(a.mouse-a.down)*(i/float(max(1,n-1))),4,gold,0);
        }
        if(a.ghost>=0&&a.first()){
            if(a.first()->fixed)ring(ground(a.first()->p),reactorReach*k,ice,1.7f,.85f,pitch);
            V p=v.world(a.mouse);
            string why=g.place(*a.first(),Kind(a.ghost),p,false,a.queueMode);
            field(p,shieldRadius(Kind(a.ghost)),ice);
            field(p,repairRadius(Kind(a.ghost)),green);
            V d=footprint(Kind(a.ghost));
            auto stroke=[&](V a0,V b0,bool edgeLine){
                line(ground(p+a0),ground(p+b0),why.empty()?green:red,edgeLine?2.25f:1.f,edgeLine?1.f:.33f);
            };
            for(float x=-d.x;x<=d.x;x+=2)stroke({x,-d.z},{x,d.z},fabsf(x)==d.x);
            for(float z=-d.z;z<=d.z;z+=2)stroke({-d.x,z},{d.x,z},fabsf(z)==d.z);
            if(!why.empty()){
                float x=clamp(a.mouse.x-114,0.f,v.w-228);
                box({x,a.mouse.z+21,228,27},deep,.94f);
                center({x+114,a.mouse.z+34},why,13,red);
            }
        }
    }

    void overview(){
        auto& v=a.v;auto& g=a.game;
        float w=v.w,h=v.h,m=w/2;
        auto& t=g.team[0];auto& foe=g.team[1];
        box({0,0,w,62},deep,.96f);box({0,61,w,1},edge);
        mark({31,30},15,gold);
        struct Stat {string title,label;Color c;};
        Stat stats[]={{"METAL",num(t.metal)+"  +"+decimal(t.income),gold},
          {"POWER",std::to_string(t.load+t.reserved)+" / "+std::to_string(t.cap),
           t.powerWait||t.freePower()<0?red:t.freePower()==0?gold:green},{"UNITS",std::to_string(t.units),ice}};
        for(int i=0;i<3;++i){
            float x=67+114.f*i;
            text(x,17,stats[i].title,11,muted,2);
            text(x,39,stats[i].label,stats[i].label.size()>10?14:17,stats[i].c,3,109);
        }
        MatchMode mode=g.practice?MatchMode::Classic:g.mode;
        bool flags=mode==MatchMode::Flags,hill=mode==MatchMode::Hill,siege=mode==MatchMode::Siege;
        bool frontier=mode==MatchMode::Frontier;
        if(frontier){
            for(int i=0;i<g.players;++i){
                float x=m+(i%2?151.f:-151.f),y=g.players==2?30.f:i<2?17.f:43.f;
                mark({x-38,y},7,teamColor(i));
                center({x+8,y},num(g.team[i].outpostTicks*dt),g.players==2?23:18,teamColor(i),3,66);
                string who=i?"AI "+std::to_string(i):"You";
                a.buttons.push_back({{x-46,y-12,92,24},0,who+"    /    "+decimal(g.team[i].outpostTicks*dt)+
                    " points    /    "+std::to_string(g.team[i].held)+" bases scoring"});
            }
        }else for(int i=0;i<2;++i){
            float x=m+(i?158.f:-158.f);
            auto& s=g.team[i];
            string label=num(ceilf(s.points));
            float fill=s.points/500;
            if(flags){
                label=std::to_string(s.captures);
                pennant({x-30,23},10,teamColor(i));
                auto& f=g.flags[i];
                center({x,46},f.dropped?"DROPPED":f.carrier?"STOLEN":"HOME",11,f.carrier?gold:muted,2);
                a.buttons.push_back({{x-45,4,90,53},OurFlag+i,i?"Locate the red flag":"Locate your flag"});
            }else{
                if(hill){fill=s.hillTicks*dt/Game::opening;label=duration(s.hillTicks*dt);}
                if(siege){
                    auto* hq=g.find(i,HQ);
                    fill=hq?hq->hp/hq->type().hp:0;label=num(ceilf(fill*100))+"%";
                }
                box({x-44,44,88,3},edge);box({x-44,44,88*fill,3},teamColor(i));
            }
            center({x,24},label,25,teamColor(i),3);
        }
        for(int i=0;i<5;++i){
            auto& b=g.beacons[i];V p{m+38*(i-2),30};
            Color c=b.contested?white:teamColor(b.owner);
            diamond(p,16,teamColor(b.owner),b.owner<0?.62f:1.f);
            if(hill&&i==2)ring(p,20,white,1.5f);
            center(p,string(1,char(65+i)),14,c,2);
            if(b.contested||(fabsf(b.claim)>0&&fabsf(b.claim)<1)){
                box({p.x-15,51,30,4},edge);
                if(g.nav.frontier())box({p.x-15,51,30*b.claim,4},teamColor(b.claimant));
                else{
                    box({p.x-max(0.f,b.claim)*15,51,15*fabsf(b.claim),4},b.claim>0?ice:red);
                    box({p.x-1,50,2,6},white);
                }
            }
            if(g.nav.frontier()){
                string tip="Base "+string(1,char(65+i))+"    /    You "+std::to_string(b.weight[0]);
                for(int s=1;s<g.players;++s)tip+="    AI "+std::to_string(s)+"  "+std::to_string(b.weight[s]);
                tip+=b.scoring()?b.owner?"    /    Rival holds":"    /    You hold":
                    b.contested?"    /    Contested":"    /    Neutral";
                a.buttons.push_back({{p.x-16,12,32,36},Jump+i,tip});
                continue;
            }
            string detail=b.contested&&!b.balance()?"Tied  /  Scoring paused":
                b.scoring()?(b.owner==0?"You hold":"Rival holds"):
                b.balance()?(b.balance()>0?"You advance":"Rival advances"):"Neutral";
            a.buttons.push_back({{p.x-16,12,32,36},Jump+i,"Beacon "+string(1,char(65+i))+
                "    /    You "+std::to_string(b.weight[0])+"    /    Rival "+std::to_string(b.weight[1])+"    /    "+detail});
        }
        string status=g.practice?"BEACONS":t.held==foe.held?"EVEN":t.held>foe.held?"ENEMY LOSING POINTS":"LOSING POINTS";
        string objective=num(float(t.held))+"   /   "+status+"   /   "+num(float(foe.held));
        if(flags)objective=g.flags[0].carrier||g.flags[0].dropped?"Recover your cyan flag to score":
            g.flags[1].carrier?"Bring red back to the cyan circle":"Take red with a land or hover unit";
        if(hill)objective="Hold C for the most time by 10:00";
        if(siege)objective=g.time<Game::opening?"HQ Siege    /    HQs recover until 10:00":"Destroy their HQ or lead on HP at 15:00";
        if(frontier)objective="Hold bases   /   +1 point each per second";
        if(g.practice)objective="Practice   /   No score limit";
        float half=flags||hill||siege||frontier?144.f:116.f;
        box({m-half,62,half*2,27},deep,.91f,2);
        center({m,75},objective,12,flags||hill||siege||frontier?gold:t.held<foe.held?red:muted,2,half*2);
        if(a.beaconTimer>0&&a.changedBeacon>=0){
            int owner=g.beacons[a.changedBeacon].owner;
            Rect b{m-116,t.powerWait||t.freePower()<0?133.f:93.f,232,28};
            box(b,deep,.93f,2);
            string event=owner<0?"Neutralized":owner?"Rival captured":"You captured";
            center({m,b.y+14},event+"   /   "+string(1,char('A'+a.changedBeacon)),14,teamColor(owner),2);
            a.buttons.push_back({b,Jump+a.changedBeacon,"Click to visit this beacon"});
        }
        string name=flags?"CTF":hill?"Hill":siege?"Siege":modeName(mode);
        text(w-365,20,g.practice?"PRACTICE":name+" / "+levelName(g.difficulty),frontier?10:11,muted,2,91,1);
        text(w-365,41,duration(g.timed()&&!g.practice?max(0.f,ceilf(g.recoveryLimit()-g.time)):g.time),17,white,4,91,1);
        if(!g.practice&&!g.timed()&&g.time<Game::opening){
            box({w-383,62,212,27},deep,.91f,2);
            center({w-277,75},"HQ recovery   /   "+duration(ceilf(Game::opening-g.time)),13,ice,2);
        }
        btn({w-271,14,53,34},Speed,num(a.speed)+"x","Change game speed");
        btn({w-209,14,83,34},Pause,"Pause","Space");
        btn({w-117,14,61,34},Sound,a.sound?"SFX":"Muted");
        btn({w-47,14,33,34},Help,"?","F1     Field manual");
        V cursor=v.world(a.mouse);
        if(cursor.x>=0&&cursor.z>=0&&cursor.x<g.nav.W&&cursor.z<g.nav.H&&
                a.mouse.z>View::top&&a.mouse.z<h-View::bottom&&!a.drag){
            auto& land=g.nav.terrain(cursor);
            box({15,h-245,226,57},panel,.94f,2);
            text(25,h-229,land.name,14,white,2);
            text(25,h-206,land.hint,11,muted,1,212);
        }
        Rect minimap=v.mini();
        box({15,h-182,226,171},panel,.96f,4);
        btn({24,h-177,84,22},MapView,v.overview()?"Return   M":"Map   M","Toggle full map and local view",false,12);
        btn({114,h-177,118,22},EdgePan,a.edgePan?"Mouse pan on  F2":"Mouse pan off  F2",
            "Move toward a side to pan. Hold Ctrl to keep the view still.",false,12);
        dc->DrawBitmap(r.map.Get(),minimap.box());
        for(auto p:g.seams)ring(v.miniPoint(p),1.8f,gold,0);
        for(auto& e:g.all)if(e.active()&&(!e.side||e.sight)){
            V p=v.miniPoint(e.p);Color c=teamColor(e.side);
            if(e.k==HQ)diamond(p,6,c);
            else ring(p,e.mobile()?1.7f:2.6f,c,0);
        }
        for(auto& b:g.beacons){
            V p=v.miniPoint(b.p);
            ring(p,7,deep,0);diamond(p,5,teamColor(b.owner));
        }
        if(flags)for(int i:{0,1}){
            ring(v.miniPoint(g.flags[i].home),6,teamColor(i),2);
            pennant(v.miniPoint(g.flags[i].p),7,teamColor(i));
        }
        if(hill)ring(v.miniPoint(g.beacons[2].p),10,white,1.5f);
        V corners[]={{0,62},{w,62},{w,h-117},{0,h-117}};
        dc->PushAxisAlignedClip(minimap.box(),D2D1_ANTIALIAS_MODE_ALIASED);
        for(int i=0;i<4;++i)line(v.miniPoint(v.world(corners[i])),v.miniPoint(v.world(corners[(i+1)%4])),white,1.5f,.86f);
        dc->PopAxisAlignedClip();
        outline(minimap,edge);
        if(sq(a.panDirection)>.0025f){
            V axis=norm(a.panDirection),across=perp(axis);
            V p{clamp(a.mouse.x+axis.x*26,16.f,w-16),clamp(a.mouse.z+axis.z*26,View::top+16,h-View::bottom-16)};
            if(p.x<260&&p.z>h-262)p.z=h-262;
            ring(p,13,deep,0,.8f);
            for(float side:{-1.f,1.f})line(p+axis*5,p-axis*3+across*(side*6),ice,2.5f);
        }
        if(t.powerWait||t.freePower()<0){
            box({m-175,95,350,32},deep,.95f,3);
            center({m,111},t.powerWait?"Order paused    /    Build a reactor (+12)":
                "Power deficit    /    Build a reactor (+12)",14,red,2,344);
        }
    }
    void orders(){
        auto& g=a.game;
        auto ids=a.idleUnits();
        int count=int(ids.size()),pages=max(1,(count+App::idleRows-1)/App::idleRows);
        a.idlePage=clamp(a.idlePage,0,pages-1);
        btn({15,74,122,33},IdlePanel,"Idle   "+std::to_string(count)+"     I",
            "Idle units include the walking HQ. Press I to select the next one.",a.idleOpen);
        if(!a.completed.empty()){
            int n=int(a.completed.size());
            auto* unit=g.get(a.completed.begin()->first);
            string what=n==1&&unit?unit->title():std::to_string(n)+" units";
            Rect b{145,74,255,33};
            box(b,b.has(a.mouse)?0x245141:panel,.97f,3);
            box({b.x,b.y,3,b.h},green);
            center({272,90},"Orders done    /    "+what,14,green,2,245);
            a.buttons.push_back({b,Finished,"Select units that just finished their orders"});
        }
        if(a.idleOpen){
            int start=a.idlePage*App::idleRows;
            int rows=min(count-start,App::idleRows);
            float bottom=146+max(1,rows)*33.f;
            Rect bg{15,113,226,bottom-105+(pages>1?35:0)};
            box(bg,deep,.97f,3);
            text(27,131,"IDLE UNITS",12,muted,2);
            text(132,131,"SELECT",11,ice,2,95,2);
            if(!count)text(27,161,"All units busy",14,white);
            for(int i=0;i<rows;++i){
                auto* b=g.get(ids[start+i]);
                Rect row{22,146+33.f*i,212,30};
                bool active=a.chosen(b->id);
                box(row,row.has(a.mouse)?0x28475a:active?0x15394a:panel);
                text(row.x+8,row.y+15,b->title(),14,active?ice:white,1,150);
                text(row.x+156,row.y+15,"#"+std::to_string(b->id),13,muted,4,48,2);
                a.buttons.push_back({row,IdleUnit+b->id,"Select and center this unit"});
            }
            if(pages>1){
                if(a.idlePage)btn({22,bottom+3,59,28},IdlePrevPage,"Prev","",false,13);
                center({128,bottom+17},std::to_string(a.idlePage+1)+" / "+std::to_string(pages),13,muted);
                if(a.idlePage+1<pages)btn({175,bottom+3,59,28},IdleNextPage,"Next","",false,13);
            }
            a.buttons.push_back({bg,0,"I    Cycle through idle units"});
        }
        auto* e=a.first();
        if(!e||!e->mobile()||a.build||e->orders.empty())return;
        float x=a.v.w-241;
        int total=int(e->orders.size()),rows=min(5,total);
        float y0=g.practice?327.f:101.f;
        Rect bg{x,y0,226,42+rows*28.f+(total>rows?24:0)};
        box(bg,deep,.93f,3);
        text(x+12,y0+18,a.selected.size()>1?"UNIT #"+std::to_string(e->id):"ORDERS",12,muted,2);
        text(x+102,y0+18,std::to_string(total)+" LEFT",12,ice,2,110,2);
        for(int i=0;i<rows;++i){
            const auto& o=e->orders[i];
            string name=o.patrol?"Patrol":"Move";
            auto* b=g.get(o.focus);
            if(o.beacon>=0)name="Secure beacon "+string(1,char('A'+o.beacon));
            else if(o.focus&&(!b||(b->side&&b->sight!=2)))name="Last position";
            else if(b){
                if(b->side)name="Engage ";
                else if(o.construction)name="Build ";
                else if(!b->mobile())name="Visit ";
                else if(e->k==Engineer&&b->mobile()&&b->hp<b->type().hp)name="Repair ";
                else name=i==total-1?"Follow ":"Meet ";
                name+=b->title();
            }
            float y=y0+48+i*28.f;
            if(!i)box({x+6,y-13,214,26},0x15394a);
            text(x+14,y,std::to_string(i+1),14,ice,4);
            text(x+36,y,name,14,i?muted:white,1,184);
            if(!o.focus&&o.beacon<0)
                text(x+105,y,num(o.p.x)+", "+num(o.p.z),13,muted,4,105,2);
        }
        if(total>rows)text(x+14,bg.y+bg.h-17,"+ "+std::to_string(total-rows)+" more",13,muted);
        a.buttons.push_back({bg,0,"Q    Append orders       /       X    Clear the selection's orders"});
    }
    bool battlePreview(){
        auto* target=a.previewTarget();
        if(!target)return false;
        auto odds=a.game.estimate(a.selected,*target);
        if(odds.chance<0)return false;
        auto& v=a.v;
        float width=330,height=143;
        float gap=clamp(target->type().size*v.scale()+22,48.f,110.f);
        float left=a.mouse.x-width-gap,right=a.mouse.x+gap;
        float x=a.mouse.x<v.w*.5f?right:left;
        float y=clamp(a.mouse.z-57,96.f,v.h-View::bottom-height-12);
        if(auto* ally=a.game.get(odds.addId)){
            V pos=v.screen(ally->p,a.game.nav.height(ally->p)+airY(ally->k));
            if(pos.z>View::top+16&&pos.z<v.h-View::bottom-16){
                float radius=max(15.f,v.scale()*ally->type().size+5);
                if(left>16&&right+width<v.w-16&&fabsf(pos.x-x-width*.5f)<width*.5f+radius)
                    x=x==right?left:right;
                ring(pos,radius,ice,2,.9f,v.pitch);
                V tag=pos-V{0,max(25.f,v.scale()*2.2f)};
                if(tag.z>View::top+12){ring(tag,10,ice,0);center(tag,"G",13,deep,2);}
            }
        }
        Color tint=odds.chance<35?red:odds.chance<65?gold:green;
        box({x,y,width,height},deep,.97f,4);
        outline({x,y,width,height},edge);box({x,y,3,height},tint);
        text(x+16,y+20,target->title(),16,white,2,206);
        text(x+222,y+20,"WIN EST.",11,muted,2,92,2);
        string nearby=std::to_string(odds.nearby)+" nearby";
        text(x+16,y+43,num(ceilf(target->hp))+" HP    /    "+nearby+" visible rivals",13,muted,1,225);
        text(x+238,y+45,std::to_string(odds.chance)+"%",24,tint,3,76,2);
        box({x+16,y+62,298,4},edge);
        if(odds.chance)box({x+16,y+62,2.98f*odds.chance,4},tint);
        string count=std::to_string(odds.able)+" of "+std::to_string(a.selected.size())+" can engage";
        text(x+16,y+83,count,13,odds.able?white:red,1);
        text(x+181,y+83,domainLabel(a.game.targetClass(*target)),12,muted,2,133,2);
        if(odds.extra!=MeshCount){
            auto& extra=spec[odds.extra];
            if(odds.addId){
                text(x+16,y+106,string("G   Add idle ")+extra.name,14,ice,2,238);
            }else{
                string site=extra.domain==Sea?"Naval yard":extra.domain==Air?"Airfield":"Land factory";
                text(x+16,y+106,"+1 "+string(extra.name)+"   /   "+site,13,ice,2,240);
            }
            text(x+256,y+106,std::to_string(odds.improved)+"%",15,green,2,58,2);
        }else text(x+16,y+106,odds.chance?"Right-click to engage":"No available reinforcement",14,ice,2,294);
        text(x+16,y+128,"Estimate at contact. Hidden units can change it.",12,muted,1,302);
        return true;
    }
    void guide(){
        if(!a.game.practice)return;
        struct Page {const char *headline,*line1,*line2,*line3,*focus;int highlight;};
        static const Page pages[]={
            {"Find your base","You command cyan. Each beacon you hold",
             "earns metal. Move toward a side to pan.","Scroll to zoom. M shows the whole map.","Find HQ",MapView},
            {"Train a builder","Select your HQ with H. Click Hover engineer",
             "below. Engineers can build on both land","and water. The walking HQ can build too.","Find HQ",Buy+Engineer},
            {"Earn more metal","Press E for your engineer, then B. Choose","Extractor and click the gold ore west of HQ.",
             "Watch your metal income rise at the top.","Find builder",Construct+Mine},
            {"Power your army","Press B and choose Power reactor. Place it",
             "on open land. It adds 12 power. At capacity,","new production waits. Your units stay active.","Find builder",Construct+Power},
            {"Open a factory","Press B, choose Land factory and click","clear ground near your base. Green marks",
             "a valid site. Use the speed button to hurry.","Find builder",Construct+Factory},
            {"Build your first tank","Press Z to select your factory. Click Main","battle tank below. Each tank uses 2 power.",
             "Quantities of 5 or 10 queue a batch.","Find factory",Buy+Tank},
            {"Chain two orders","Press Q. Right-click two spots on land.",
             "Press Q again to leave queue mode. Click","Orders done to find the tank or I to cycle idle.","Find tank",QueueMode},
            {"Pick a stance","Select Defense for 10% less hull damage",
             "or Attack for 10% more damage dealt.","Balanced restores the original values.","Find tank",DefenseMode},
            {"Take beacon A","With the tank selected, right-click the A","above the ring. Wait until it turns cyan.",
             "Greater capture strength wins. Ties stall.","Find beacon A",Jump},
            {"Ready for a match","Try more builds here or start fresh with","your chosen opponent. F1 opens the field",
             "manual. Space pauses the game.","Find HQ",0}
        };
        static_assert(sizeof(pages)/sizeof(*pages)==Ready+1);
        auto& p=pages[a.lesson];
        bool done=a.lessonDone();
        float x=a.v.w-365,y=74;
        Rect pane{x,y,350,242};
        box(pane,deep,.97f,4);
        text(x+17,y+22,"PRACTICE     /     "+std::to_string(a.lesson+1)+" OF "+std::to_string(Ready+1),12,ice,2);
        btn({x+236,y+8,103,28},Reset,"End practice","Return to deployment",false,12);
        for(int i=0;i<=Ready;++i)box({x+17+i*32.f,y+44,28,3},i<a.lesson?ice:i==a.lesson?gold:edge);
        text(x+17,y+70,p.headline,21,white,2);
        text(x+17,y+103,p.line1,14,white,1,320);
        text(x+17,y+125,p.line2,14,white,1,320);
        text(x+17,y+147,p.line3,14,white,1,320);
        string status=a.lesson==Orientation?"Practice has no time limit. The AI waits.":
            a.lesson==Ready?"Start match resets your practice base.":done?"Complete    /    Continue when ready":"Try it now or skip ahead";
        float progress=0;
        if(!done&&a.lesson>=FirstWorker&&a.lesson<=FirstTank){
            const Kind jobs[]={Engineer,Mine,Power,Factory,Tank};
            Kind job=jobs[a.lesson-FirstWorker];
            if(auto *site=a.game.find(0,job,false)){
                progress=site->progress;
                status=progress>0?"Building    "+num(progress*100)+"%":"Waiting for a builder";
            }else for(auto& factory:a.game.all)
                if(!factory.side&&!factory.queue.empty()&&factory.queue.front()==job){
                    progress=max(0.f,factory.built)/spec[job].seconds;
                    status=factory.job==Job::Metal?"Waiting for metal":factory.job==Job::Power?"Waiting for power":
                        "Training    "+num(progress*100)+"%";
                    break;
                }
        }
        text(x+17,y+177,status,13,done?green:progress?ice:muted,2);
        if(progress>0){
            box({x+151,y+175,182,4},edge);
            box({x+151,y+175,182*progress,4},ice);
        }
        btn({x+15,y+198,126,32},LessonFocus,p.focus,"Select and center the relevant unit",false,13);
        if(a.lesson>Orientation)btn({x+148,y+198,65,32},LessonBack,"Back","Previous step",false,13);
        bool end=a.lesson==Ready;
        btn({x+220,y+198,115,32},end?Start:LessonNext,end?"Start match":done?"Next":"Skip",
            end?"Start a new match with the selected AI":"Show the next lesson",done,14);
        a.buttons.push_back({pane,0,""});
        if(!done&&!progress){
            int target=p.highlight;
            if(a.lesson>=FirstMine&&a.lesson<=FirstFactory&&!a.build)target=Build;
            if(a.lesson==FirstBeacon){
                V pos=a.v.beaconLabel(a.game.beacons[0].p);
                if(pos.z>90&&pos.z<a.v.h-188&&pos.x<x-24)ring(pos,22+2*sinf(a.clock*4),white,2);
            }else for(auto& b:a.buttons)if(b.id==target)outline(b.rect,ice,1,2.5f);
        }
    }
    void console(){
        auto& g=a.game;auto& v=a.v;float w=v.w,h=v.h;
        Entity* e=a.first();
        float y=h-117;
        box({253,y,w-268,106},panel,.96f,4);
        box({253,y,3,106},ice);
        if(a.build&&e&&(e->builds()||e->fixed)){
            text(273,y+26,a.queueMode&&!e->fixed?"Queue build":"Construction",19,white,2);
            V cursor=v.world(a.mouse);
            if(a.ghost>=0)g.place(*e,Kind(a.ghost),cursor,false);
            text(273,y+53,a.ghost>=0?titleOf(g.nav.model(Kind(a.ghost),cursor)):"Select a site",13,gold);
            btn({273,y+69,126,26},Back,"Back    Esc");
            if(e->fixed){
                btn({425,y+14,194,73},Construct+Power,"Reactor    140 M    +12 P","Place on land inside the HQ circle.",true);
                btn({632,y+14,186,73},Buy+Engineer,"Train engineer   90 M","For full construction",false);
                text(837,y+34,"Engineers build every structure.",16,white,2);
                text(837,y+65,"Press B once the first engineer is ready.",14,muted);
                return;
            }
            float bw=(w-448)/6;
            for(int i=0;i<=ShieldHub-Mine;++i){
                auto k=Kind(Mine+i);auto& s=spec[k];
                Rect b{425+bw*(i%6),y+10+46*(i/6),bw-5,41};
                bool hot=b.has(a.mouse),on=a.ghost==k;
                box(b,on?gold:hot?0x28475a:0x192e3d,1,2);outline(b,on?gold:hot?ice:edge);
                center({b.x+b.w/2,b.y+12},s.name,13,on?deep:white,2,b.w-3);
                string power=k==Power?"+12":std::to_string(drain(k));
                center({b.x+b.w/2,b.y+29},num(s.cost)+" M    "+power+" P",12,on?deep:k==Power?green:gold,1,b.w-3);
                string hint=k==Mine?mineHint(g):s.hint;
                a.buttons.push_back({b,Construct+k,hint+"    /    "+num(s.cost)+" metal"});
            }
            return;
        }
        if(e){
            auto& s=e->type();
            auto sites=a.producers();
            bool group=sites.size()>1;
            string title=a.selected.size()>1?std::to_string(a.selected.size())+" selected":e->title();
            if(group)title=std::to_string(sites.size())+(e->k==Factory?" land factories":e->k==Yard?" naval yards":" airfields");
            text(274,y+25,title,21,white,2);
            string sub=e->progress<1?"Building   "+num(e->progress*100)+"%":e->waits(g.nav)?"Waiting for an idle dropship":e->returning?"Returning to base":s.hint;
            if(e->fixed)sub="Fixed HQ  /  trains engineers and builds reactors";
            if(e->k==Mine&&e->up())sub="Producing "+decimal((e->wet?6:4)*g.rate())+" metal per second";
            if(e->up()&&shieldMax(e->k)){
                sub="Shield   "+num(e->shield)+" / "+num(shieldMax(e->k));
                if(e->shieldDelay>0)sub+="     Recharge in "+num(ceilf(e->shieldDelay))+"s";
                else sub+=e->shield<shieldMax(e->k)?"     Recharging":"     Ready";
            }
            if(e->up()&&e->k==Turret&&e->wet)sub="Local sea defense  /  1 power";
            if(a.selected.size()>1){
                int strength=0;
                for(int id:a.selected)if(auto unit=g.get(id);unit&&unit->up()&&!unit->reboot)
                    strength+=captureWeight(unit->k,unit->fixed);
                sub="Capture   "+std::to_string(strength)+"     /     Right-drag to form a line";
            }
            if(group)sub="Right-click to set a shared rally point";
            if(e->reboot>0)sub="Emergency recovery   /   "+num(ceilf(e->reboot))+"s remaining";
            text(274,y+53,sub,14,muted,1,340);
            string details=num(e->hp)+" / "+num(s.hp)+"   HP";
            if(e->up()&&(drain(e->k)||supply(e->k)))
                details+="     /     "+(supply(e->k)?"+"+std::to_string(supply(e->k)):std::to_string(drain(e->k)))+" power";
            if(targets(e->k,e->wet))details+="    /    "+targetLabel(e->k,e->wet);
            text(274,y+81,group?"Orders go to the shortest queue":a.selected.size()>1?"Shift   Queue orders     /     P   Patrol":details,13,ice,2);
            float x=621;
            if(e->progress<1&&a.selected.size()==1){
                btn({x,y+24,176,58},CancelSite,"Cancel project","Recover unbuilt metal");
                text(x+196,y+38,"Refund   "+num(e->type().cost*(1-e->progress))+" metal",15,gold);
                text(x+196,y+68,"Right-click with a builder to resume.",14,muted);
            }else if(!sites.empty()){
                int available=0,running=0,queued=0,waiting=0,repeating=0;
                for(auto& f:g.all)if(f.up()&&!f.side&&f.k==e->k)++available;
                for(auto f:sites){
                    running+=g.producing(*f);queued+=int(f->queue.size());
                    waiting+=!f->queue.empty()&&!g.producing(*f);repeating+=f->repeat;
                }
                box({253,y-46,246,37},panel,.96f,2);
                text(268,y-28,"QUANTITY",12,muted,2);
                int amounts[]={1,5,10};
                for(int i=0;i<3;i++)btn({343+i*51.f,y-43,46,31},BatchOne+i,std::to_string(amounts[i]),
                    "Total units per click. Shift-click always adds five.",a.batch==amounts[i]);
                if(available>1)btn({506,y-46,149,37},AllSites,"Select all   ("+std::to_string(available)+")",
                    "Share the order across these production buildings",group&&int(sites.size())==available);
                int slots=max(4,slotsFor(e->k));
                float bw=(w-x-43)/slots;
                for(int i=0;i<slotsFor(e->k);++i){
                    Kind k=product(e->k,i);auto& u=spec[k];
                    Rect b{x+i*bw,y+6,bw-5,57};
                    bool locked=heavy(k)&&!g.team[0].core;
                    box(b,b.has(a.mouse)?0x2e5063:0x1b3243,1,2);outline(b,edge);
                    text(b.x+8,b.y+12,u.name,slots==5?13:14,locked?dim:white,2,b.w-10);
                    string seconds=decimal(g.nav.frontier()?ceilf(u.seconds/g.rate()):u.seconds/g.rate())+"s";
                    string cost=num(u.cost)+" M    "+std::to_string(drain(k))+" P    "+seconds;
                    text(b.x+8,b.y+30,locked?"TECH CORE":cost,12,locked?red:gold,2,b.w-10);
                    text(b.x+8,b.y+46,targetLabel(k),11,locked?dim:ice,2,b.w-10);
                    string hint=string(u.hint)+(targets(k)?"    /    Targets   "+targetLabel(k):"    /    Support");
                    if(captureWeight(k))hint+="    /    Capture "+std::to_string(captureWeight(k));
                    a.buttons.push_back({b,Buy+k,hint});
                }
                if(e->k==HQ){
                    bool fullBuild=!e->fixed||g.find(0,Engineer);
                    if(fullBuild){
                        btn({x+bw,y+11,bw-5,49},Build,e->fixed?"Engineer build   B":"Build    B","Open all construction",true);
                        Kind next=!g.find(0,Mine,false)?Mine:!g.find(0,Factory,false)?Factory:Power;
                        btn({x+bw*2,y+11,bw-5,49},Suggest+next,spec[next].name,
                            next==Mine?mineHint(g):spec[next].hint);
                    }
                    if(e->fixed)btn({x+bw*(fullBuild?3:1),y+11,bw-5,49},LocalPower,"HQ reactor",
                        "Place a nearby reactor without an engineer. 140 metal, +12 power");
                    if(!fullBuild)text(x+bw*2+12,y+35,e->queue.empty()?"Train an engineer for all buildings.":"Training unlocks the Build menu.",14,gold,1,315);
                }
                bool loop=repeating==int(sites.size());
                btn({x,y+67,112,29},Repeat,loop?"Repeat on":repeating?"Repeat mixed":"Repeat off","R   Cycle selected queues",loop,13);
                btn({x+121,y+67,100,29},Cancel,"Remove","Remove one unit from the longest queue",false,13);
                string queue="Right-click to set rally";
                if(e->mobile())queue="Right-click to move";
                if(!e->queue.empty()){
                    Kind k=e->queue.front();
                    string state=e->built<0?"":num(100*e->built/spec[k].seconds)+"%";
                    if(e->job==Job::Power)state+="  Paused, need "+std::to_string(drain(k)-g.team[0].freePower())+" more power";
                    if(e->job==Job::Tech)state+="  Needs Tech Core";
                    if(e->job==Job::Metal)state+="  Needs metal";
                    queue=std::to_string(e->queue.size())+" queued   /   "+spec[k].name+"   "+state;
                }
                if(group)queue=std::to_string(running)+" building   /   "+std::to_string(queued)+" total   /   "+std::to_string(waiting)+" waiting";
                text(x+235,y+81,queue,13,waiting?gold:ice,1,w-x-264);
            }else if(e->up()&&shieldMax(e->k)&&a.selected.size()==1){
                text(x,y+33,e->mobile()?"Right-click an ally to escort it.":"Protects nearby units and buildings.",16,ice,2);
                text(x,y+67,"Radius "+num(shieldRadius(e->k))+"    /    Recharge starts after 6s    /    One shield per hit",14,muted);
            }else if(e->up()&&e->k==Depot){
                text(x,y+33,e->repairFlash?"Repairing nearby units":"Ready to repair",16,green,2);
                text(x,y+67,"Move damaged units inside the green ring to recover 19 HP per second.",14,muted);
            }else if(e->mobile()){
                if(e->builds())btn({x,y+24,159,58},Build,"Build    B","Open construction",true);
                else btn({x,y+24,159,58},Stop,"Stop    X");
                text(x+188,y+41,e->k==Engineer?"Right-click an ally to follow and repair    /    9 HP per second":"Right-click    Move or attack",15,white);
                text(x+188,y+69,"Shift    Add order       P + right-click    Patrol       X    Stop",14,muted);
            }
        }else{
            text(274,y+29,"Field command",21,white,2);
            text(274,y+57,"Drag to select. Right-click to move. Scroll to zoom.",15,muted);
            text(274,y+82,a.game.practice?"Practice    /    Take your time":string(modeName(g.mode))+"    /    F1 for rules",13,gold);
            btn({w-447,y+28,127,50},All,"Army    Tab");
            btn({w-309,y+28,132,50},Worker,"Engineer    E");
            btn({w-166,y+28,128,50},Center,"HQ    H");
        }
        if(!a.build){
            float x=w-548;
            bool mobile=e&&e->mobile();
            if(mobile){
                btn({x,y-46,127,37},QueueMode,a.queueMode?"Queue on    Q":"Queue    Q",
                    "Append moves, targets and construction until Q or Esc",a.queueMode);
                bool same=true,armed=false;
                for(int id:a.selected)if(auto* unit=g.get(id);unit&&unit->mobile()){
                    if(unit->stance!=e->stance)same=false;
                    if(unit->type().damage)armed=true;
                }
                btn({x+133,y-46,127,37},BalancedMode,"Balanced","F3    Restore standard values",
                    same&&e->stance==Stance::Balanced);
                btn({x+266,y-46,127,37},DefenseMode,"Defense   -10%","F4    Take 10% less hull damage after shields",
                    same&&e->stance==Stance::Defense);
                Rect attack{x+399,y-46,127,37};
                if(armed)btn(attack,AttackMode,"Attack   +10%","F5    Deal 10% more damage. Support units keep their stance.",
                    same&&e->stance==Stance::Attack);
                else{
                    box(attack,panel);
                    center({attack.x+63,attack.y+18},"Attack   N/A",14,dim,2);
                    a.buttons.push_back({attack,0,"Support units cannot attack"});
                }
            }
            if(mobile&&producer(e->k))return;
            if(mobile)x=253;
            float cell=mobile?min(133.f,(w-811)/4):133.f;
            for(int i=0;i<4;++i){
                static const char* title[]={"Land    Z","Naval    C","Air    V","Engineer    E"};
                btn({x+i*cell,y-46,cell-6,37},i==3?Worker:Scout+40+i,title[i],"Select and locate");
            }
        }
    }
    void roleGuide(float x,float y){
        text(x+34,y-207,"Each column shows which targets a unit can engage.",16,gold,1);
        text(x+43,y-169,"UNIT",12,muted,2);
        int index=0;
        for(auto category:{OnLand,OnWater,InAir,Submerged})
            center({x+300+74.f*index++,y-169},domainLabel(category),14,ice,2);
        center({x+624,y-169},"Capture",14,gold,2);
        int row=0;
        auto item=[&](Kind kind,bool atSea=false){
            float lineY=y-144+20*row;
            if(row++%2==0)box({x+34,lineY-10,642,20},edge,.27f);
            text(x+43,lineY,atSea?"Torpedo buoy":kind==HQ?"HQ  /  mech or fixed":spec[kind].name,14,white,1,210);
            int column=0;
            for(auto category:{OnLand,OnWater,InAir,Submerged}){
                V at{x+300+74.f*column++,lineY};
                if(targets(kind,atSea)&category)ring(at,4.6f,ice,0);
                else line(at-V{3,0},at+V{3,0},edge,1.5f);
            }
            int weight=captureWeight(kind);
            center({x+624,lineY},kind==HQ?"3  /  0":weight?std::to_string(weight):"-",14,weight?gold:dim,2);
        };
        for(auto k:{Raider,Tank,Truck,Arty,Engineer,ShieldPack,Boat,Cruiser,Sub,Ship,Jet,Ferry,Gunship,Bomber,
                    Leviathan,HQ,Turret,Flak})item(k);
        item(Turret,true);
    }
    void fieldGuide(float x,float y){
        text(x+34,y-207,"Right-click a beacon letter to send your selection into the ring.",16,gold,1);
        int i=0;
        auto row=[&](string title,string detail,Color tint=ice){
            float at=y-167+i++*26;
            text(x+34,at,title,15,tint,2,146);
            text(x+190,at,detail,15,white,0,492);
        };
        row("Capture","Each color shows one side's strength inside the ring.",gold);
        row("Advantage","The stronger side advances. The bigger the lead, the faster.",gold);
        row("Ties","Equal opposing strength freezes progress and income.",gold);
        row("Scoring","An owned beacon scores while empty or ahead.",gold);
        row("HQ recovery","HQs recover until 10:00, or all match in Frontier.",gold);
        Surface bank=a.game.nav.id==MapId::Badlands?Surface::Salt:
                     a.game.nav.id==MapId::Delta?Surface::Reeds:Surface::Marsh;
        for(auto terrain:{Surface::Plain,Surface::Road,Surface::Ridge,bank,Surface::Shoal,Surface::Water})
            row(rule(terrain).name,rule(terrain).hint);
        row("Repairs","Move into a depot's green ring to restore 19 HP per second.",green);
        row("Escort","Right-click a friend with an engineer to repair 9 HP per second.",green);
        row("Shields","Build a base shield or train a carrier at a land factory.",green);
        row("Recharge","One shield absorbs each hit. Recharge begins after 6 seconds.",green);
    }
    void modeGuide(float x,float y){
        text(x+34,y-207,"Every beacon earns metal. The match type decides how you win.",16,gold,1);
        auto entry=[&](MatchMode mode,float top,const char* a1,const char* a2,const char* a3){
            bool selected=a.game.mode==mode;
            if(selected)box({x+24,top-10,662,63},0x15394a);
            text(x+34,top,modeName(mode),15,selected?gold:ice,2);
            text(x+173,top,a1,15,white,1);
            text(x+173,top+19,a2,15,muted,0);
            text(x+173,top+38,a3,15,muted,0);
        };
        entry(MatchMode::Classic,y-168,"Hold more beacons to drain your rival's 500 points.",
            "HQs recover for the first 10 minutes. Then each extra beacon",
            "drains 1 point per second. Win by points or destroy the rival HQ.");
        entry(MatchMode::Blitz,y-102,"Lead on points at 10:00. HQs always recover.",
            "Income, building, training and capture speed double.",
            "More scoring beacons break a tie. Equal totals mean a draw.");
        entry(MatchMode::Flags,y-36,"Right-click the red flag with a land or hover unit. Most returns win.",
            "Bring it to the cyan circle with your flag home. Recover a drop by",
            "touching it or waiting 20s. Click a score to find a flag. Ends at 10:00.");
        entry(MatchMode::Hill,y+30,"Own C for the most time by 10:00. Other beacons earn metal.",
            "Send hover-raiders or train dropships to ferry your land units.",
            "The clock stops counting for the owner when tied or outnumbered.");
        entry(MatchMode::Siege,y+96,"Destroy the rival HQ after 10:00. Until then, HQs recover.",
            "If both survive to 15:00, the healthier HQ wins.",
            "Equal results in Siege, Flag or Hill are draws.");
        entry(MatchMode::Frontier,y+162,"Choose Rust Badlands or Verdant Delta for 1 to 3 rival AIs.",
            "Hold abandoned bases for 1 point per second each. Hover units",
            "can reach island E. Highest score at 20:00 wins. Ties are draws.");
    }
    void overlay(){
        float w=a.v.w,h=a.v.h,m=w/2,y=h/2;
        box({0,0,w,h},deep,.65f);
        if(a.help){
            float x=m-355;box({x,y-303,710,606},panel,.99f,5);box({x,y-303,710,4},gold);
            text(x+34,y-256,"Field manual",30,white,2);
            const char* tabs[]={"Controls","Unit roles","Field rules","Modes"};
            for(int j=0;j<4;++j)btn({x+246+109.f*j,y-273,102,36},ManualControls+j,tabs[j],"",a.manual==ManualControls+j);
            if(a.manual==ManualRoles)roleGuide(x,y);
            else if(a.manual==ManualField)fieldGuide(x,y);
            else if(a.manual==ManualModes)modeGuide(x,y);
            else{
            text(x+34,y-207,"Open Modes to see how to win. Use Tab to turn pages.",17,gold,1);
            const char* rows[][2]={
                {"Select and move","Left-drag a group. Right-click ground or a visible enemy."},
                {"Formation","Right-drag a line. Hold Shift to add another order."},
                {"Queue orders","Q toggles append for up to 24 steps. X clears orders."},
                {"Idle units","I cycles idle units. Click Orders done to select finishers."},
                {"Stance","F3 balanced   /   F4 defense -10% hull   /   F5 attack +10%"},
                {"Mouse pan","Move toward any side. Ctrl holds still. F2 toggles mouse pan."},
                {"Camera","WASD or middle-drag to pan. Scroll to zoom. M shows the map."},
                {"Select","Tab army   /   H HQ   /   E engineer   /   Z C V factories"},
                {"Start","Build with the mech or train an engineer at a fixed HQ."},
                {"Construction","Press B to build. Put an extractor on a gold deposit."},
                {"Production","Pick 1, 5 or 10. Select all splits orders. R repeats."},
                {"Harvest","Drive through trees for 1 metal and rocks for 2. Once each."},
                {"Power","Units use power for life. A reactor adds 12 and restarts jobs."},
                {"Smart rally","Right-click allies to follow or repair. P + right-click patrols."},
                {"Air bridge","Order tanks to the island. Idle dropships ferry them."},
                {"Groups","Ctrl + 1-9 assigns. Press a number to recall the group."},
                {"Control","Right-click a beacon label to secure it before moving on."},
                {"Phase 2","Extra Tech Cores give backup. Losing all pauses heavy jobs."},
                {"Win estimate","Hover a visible rival. G adds the suggested idle unit."},
                {"Match","Home resets tilt. Space pauses."}};
            int i=0;for(auto& row:rows){
                text(x+34,y-169+i*20,row[0],15,ice,2);
                text(x+190,y-169+i*20,row[1],15,white,0,504);i++;
            }
            }
            btn({x+34,y+233,642,41},Help,"Return    /    Esc", "",true,16);
        }else{
            int win=a.game.winner;
            box({m-232,y-166,464,332},panel,.98f,4);box({m-232,y-166,464,4},gold);
            auto& g=a.game;
            bool draw=win==(g.nav.frontier()?4:2);
            center({m,y-103},win<0?"Paused":win==0?"Victory":draw?"Draw":"Defeat",40,white,3);
            auto score=[&](int side){
                auto& s=g.team[side];
                if(g.mode==MatchMode::Flags)return std::to_string(s.captures);
                if(g.mode==MatchMode::Hill){
                    char t[20];sprintf_s(t,"%.2fs",s.hillTicks*dt);return string(t);
                }
                if(g.mode==MatchMode::Siege){
                    auto* hq=g.find(side,HQ);return num(hq?ceilf(hq->hp):0)+" HP";
                }
                return num(ceilf(s.points));
            };
            if(win>=0&&g.nav.frontier()){
                float step=416.f/g.players;
                for(int i=0;i<g.players;++i){
                    float x=m-208+(i+.5f)*step;
                    center({x,y-68},i?"AI "+std::to_string(i):"You",12,teamColor(i),2);
                    center({x,y-50},decimal(g.team[i].outpostTicks*dt),16,teamColor(i),2);
                }
            }else center({m,y-53},win<0?string(g.nav.name())+"   /   "+(g.practice?"Practice":string(modeName(g.mode))):
                string(modeName(g.mode))+"    /    "+score(0)+"  -  "+score(1),17,ice,1,430);
            if(win>=0)center({m,y-31},g.nav.frontier()?g.result:g.result+"   /   "+duration(g.time),13,muted,1,430);
            btn({m-186,y-14,372,49},win<0?Pause:Start,win<0?"Resume":"Play again","",true,16);
            btn({m-186,y+44,372,44},Reset,"Return to deployment");
            btn({m-186,y+98,372,40},Exit,"Exit game");
        }
    }
};
void App::hud(){
    auto dc=r.ui.Get();dc->BeginDraw();buttons.clear();
    Paint p{*this,r,dc};
    if(menu)p.menu();else{p.battlefield();p.overview();p.orders();p.console();p.guide();}
    if(help||paused||game.winner>=0){buttons.clear();p.overlay();}
    if(!menu&&!help&&!paused&&game.winner<0){
        string tip;
        if(hover)if(auto e=game.get(hover)){
            tip=e->title();
            if(targets(e->k,e->wet))tip+="    /    Targets   "+targetLabel(e->k,e->wet);
            if(e->side&&!selected.empty()){
                int able=0;
                for(auto id:selected)if(auto* unit=game.get(id);unit&&game.canHit(*unit,*e))++able;
                tip=string(domainLabel(game.targetClass(*e)))+"    /    "+e->title()+
                    "    /    "+std::to_string(able)+" of "+std::to_string(selected.size())+" can engage";
            }
            if(!e->side&&e->up()){
                if(e->mobile())tip+="    /    Capture "+std::to_string(captureWeight(e->k,e->fixed));
                if(auto* shield=game.protector(*e))tip+="    /    Shield "+num(shield->shield)+" of "+num(shieldMax(shield->k));
                if(e->repairFlash>0)tip+="    /    Repairing";
            }
        }
        for(auto& beacon:game.beacons)if(dist(mouse,v.beaconLabel(beacon.p))<=16)
            tip="Right-click to secure this beacon before continuing the queue.";
        for(auto& b:buttons)if(b.rect.has(mouse))tip=b.hint;
        if(build&&ghost>=0&&first()&&!first()->fixed&&mouse.z>62&&mouse.z<v.h-118)
            tip="Click to place   /   Shift-click for more sites   /   Right-click to cancel";
        if(notice>0)tip=message;
        if(Rect{55,0,117,62}.has(mouse)){
            auto& t=game.team[0];
            tip="Metal    +"+decimal(t.income)+"/s    /    Collected "+std::to_string(t.recovered())+
                " from "+std::to_string(t.trees)+" trees and "+std::to_string(t.rocks)+" rocks";
        }
        if(Rect{174,0,111,62}.has(mouse)){
            auto& t=game.team[0];
            tip="Power    /    "+std::to_string(t.load)+" in use    /    "+std::to_string(t.reserved)+
                " reserved    /    "+std::to_string(abs(t.freePower()))+(t.freePower()<0?" short":" free");
        }
        if(!p.battlePreview()&&!tip.empty()){
            float w=clamp(18.f+float(tip.size())*8.3f,116.f,605.f);
            p.box({(v.w-w)/2,v.h-210,w,32},deep,.94f,3);
            p.center({v.w/2,v.h-194},tip,14,notice>0?gold:white,1,w);
        }
    }
    check(dc->EndDraw());
}
}
