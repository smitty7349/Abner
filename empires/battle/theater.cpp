// One encounter process. No profile loader, network connection or audio engine.
#include "app.h"
#include "encounter.h"
#include <shellapi.h>
#include <chrono>
#include <memory>

namespace theater {
constexpr unsigned deep=0x091620,night=0x102737,mute=0xA9C0CF,edge=0x324B60;
constexpr unsigned white=0xF5FAFF,blue=0x4CE5FF,red=0xFF805D,gold=0xFFCA64;
unsigned tint(int side){return side<0?gold:side?red:blue;}
string num(int i){return std::to_string(i);}
string scoreText(int ticks){
    return num(ticks/20)+"."+num((ticks%20)/2)+(ticks%2?"5":"0");
}
string duration(int ticks){
    int s=(max(0,ticks)+19)/20;
    return num(s/60)+":"+(s%60<10?"0":"")+num(s%60);
}
bool held(int key){return (GetKeyState(key)&0x8000)!=0;}
struct Canvas {
    Renderer& r;
    ID2D1RenderTarget* dc;
    explicit Canvas(Renderer& target):r(target),dc(r.ui.Get()){}
    ID2D1SolidColorBrush* color(unsigned rgb,float alpha=1){
        r.ink->SetColor(D2D1::ColorF(rgb,alpha));return r.ink.Get();
    }
    void box(Rect b,unsigned rgb,float opacity=1){dc->FillRectangle(b.box(),color(rgb,opacity));}
    void line(V a,V b,unsigned rgb,float w=1,float alpha=1){
        dc->DrawLine({a.x,a.z},{b.x,b.z},color(rgb,alpha),w);
    }
    void label(Rect b,const string& text,float size,unsigned rgb,int align=0,bool bold=false){
        int id=int(size)*10+(bold?3:0)+align;
        auto& style=r.styles[id];
        if(!style){
            check(r.fonts->CreateTextFormat(L"Segoe UI",nullptr,bold?DWRITE_FONT_WEIGHT_BOLD:
                DWRITE_FONT_WEIGHT_SEMI_BOLD,DWRITE_FONT_STYLE_NORMAL,DWRITE_FONT_STRETCH_NORMAL,
                size,L"en-us",style.GetAddressOf()));
            style->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
            style->SetTextAlignment(align==0?DWRITE_TEXT_ALIGNMENT_LEADING:
                align==1?DWRITE_TEXT_ALIGNMENT_CENTER:DWRITE_TEXT_ALIGNMENT_TRAILING);
            style->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        }
        std::wstring wide(text.begin(),text.end());
        dc->DrawText(wide.c_str(),UINT32(wide.size()),style.Get(),b.box(),color(rgb),D2D1_DRAW_TEXT_OPTIONS_CLIP);
    }
};
struct Field {
    Sortie sortie;
    Game& g;
    Renderer r;
    View v;
    HWND window=nullptr;
    V mouse{},anchor{},previous{};
    int drag=0;
    bool briefing=true,paused=true,cancelled=false,finished=false,compact=false,fast=false;
    vector<int> selected;
    float elapsed=0,notice=0;
    string message;
    struct Button {Rect box;int code;};
    vector<Button> buttons;
    enum {Begin=1000,Withdraw,Confirm,All,Reserves,Focus,Brace,Push,Stop,Overview,Pause,Base,Speed,
          Post=1100,Unit=1200};
    explicit Field(Mission mission):sortie(mission),g(sortie.g){
        v.area=g.nav;v.intro=false;
        select(All);
    }
    void overview(){
        v.center=sortie.center;v.targetSpan=0;
        v.span=min(v.maxSpan()-2,max(124.f,62*v.w/v.playHeight()));
        v.adjust();
    }
    void clearDrag(){drag=0;}
    bool picked(int id)const{return std::find(selected.begin(),selected.end(),id)!=selected.end();}
    static bool available(const Entity& e){return e.side==0&&e.mobile()&&e.up();}
    bool reserve(const Entity& e)const{return e.orders.empty()&&dist(e.p,sortie.home[0])<20;}
    V at(V p)const{return v.screen(p,g.nav.height(p));}
    V at(const Entity& e)const{return v.screen(e.p,g.nav.height(e.p)+airY(e.k));}
    void alert(const string& text){notice=2.5f;message=text;}
    void select(int code){
        selected.clear();
        for(auto& e:g.all)if(available(e)&&(code==All||(code==Reserves&&reserve(e))||code==Unit+int(e.k)))
            selected.push_back(e.id);
    }
    void focus(){
        V p{};int n=0;
        for(int id:selected)if(auto* e=g.get(id)){p+=e->p;++n;}
        v.focus(n?p/float(n):sortie.home[0]);v.span=min(v.span,59.f);v.adjust();
    }
    void orders(V world,int goal=-1,int target=0,bool append=false){
        if(selected.empty()){alert("Select a squad first. Q selects all troops.");return;}
        int n=0;
        for(int id:selected)if(auto* unit=g.get(id)){
            V p=world+Sortie::formation(n);
            if(!target&&unit->type().domain==Land)p=g.nav.snapLand(p,unit->p);
            if(g.command(*unit,p,append,target,false,goal))++n;
        }
        if(n==0)alert(target?"This squad cannot engage that target.":"No route. Try a nearer destination.");
        else if(target&&n<int(selected.size()))alert(num(n)+" units can engage that target.");
    }
    void action(int code){
        if(sortie.done()){
            if(code==Confirm)finished=true;
            return;
        }
        if(code==Pause){paused=true;clearDrag();return;}
        if(code==Begin){briefing=paused=false;return;}
        if(code==Withdraw){cancelled=true;return;}
        if(paused)return;
        if(code>=Post&&code<Post+3)orders(sortie.post[code-Post],code-Post,0,held(VK_SHIFT));
        if(code==All||code==Reserves||code>=Unit)select(code);
        if(code==Focus)focus();
        if(code==Speed)fast=!fast;
        if(code==Base){
            auto* depot=g.find(0,Depot);
            orders(depot?depot->p:sortie.home[0]);
        }
        if(code==Overview)overview();
        if(code==Stop||code==Brace||code==Push){
            for(int id:selected)if(auto* e=g.get(id)){
                if(code==Stop)e->orders.clear();
                else e->setStance(code==Brace?Stance::Defense:Stance::Attack);
            }
        }
    }
    void key(int k){
        if(sortie.done()){
            if(k==VK_RETURN||k==VK_ESCAPE)action(Confirm);
            return;
        }
        if(paused){
            if(k==VK_RETURN||k==VK_ESCAPE||k==VK_SPACE)action(Begin);
            return;
        }
        if(k==VK_ESCAPE||k==VK_SPACE){action(Pause);return;}
        if(k>='1'&&k<='3')action(Post+k-'1');
        if(k=='Q')action(All);
        if(k=='R')action(Reserves);
        if(k=='M')action(Overview);
        if(k=='F')action(Focus);
        if(k=='X')action(Stop);
        if(k=='T')action(Speed);
        if(k=='H')compact=!compact;
        if(k==VK_F2)action(Brace);
        if(k==VK_F3)action(Push);
    }
    Entity* nearest(int side){
        Entity* hit=nullptr;float best=1e6f;
        for(auto& e:g.all)if(e.side==side&&e.active()&&(!side||g.seen(e,0)==2)){
            float d=dist(at(e),mouse);
            if(d<best&&d<max(12.f,e.type().size*v.scale()*1.35f)){hit=&e;best=d;}
        }
        return hit;
    }
    void down(int button){
        if(button==1)for(auto entry:buttons)if(entry.box.has(mouse)){action(entry.code);return;}
        if(paused||sortie.done())return;
        if(button==4){
            if(auto* e=nearest(0);e&&available(*e))select(Unit+e->k);
            return;
        }
        drag=button;anchor=previous=mouse;
    }
    void move(V point){
        mouse=point;
        if((drag==2&&dist(mouse,anchor)>5)||drag==3){
            drag=3;v.targetSpan=0;
            V delta=(previous-mouse)/v.scale();
            v.center+=V{delta.x,delta.z/v.pitch};v.adjust();previous=mouse;
        }
    }
    void up(int button,bool shift){
        int previousDrag=drag;clearDrag();
        if(previousDrag!=button||paused||sortie.done())return;
        if(button==2){
            if(auto* e=nearest(1)){orders(e->p,-1,e->id,shift);return;}
            for(int i=0;i<3;++i)if(dist(mouse,at(sortie.post[i])-V{0,Beacon::radius*v.scale()*v.pitch})<16){
                orders(sortie.post[i],i,0,shift);return;
            }
            for(int i=0;i<3;++i)if(dist(mouse,at(sortie.post[i]))<max(22.f,v.scale()*3)){
                orders(sortie.post[i],i,0,shift);return;
            }
            orders(v.world(mouse),-1,0,shift);
        }else{
            if(!shift)selected.clear();
            if(dist(mouse,anchor)<5){
                if(auto* e=nearest(0);e&&available(*e)){
                    if(picked(e->id))selected.erase(std::find(selected.begin(),selected.end(),e->id));
                    else selected.push_back(e->id);
                }
            }else{
                Rect box={min(anchor.x,mouse.x),min(anchor.z,mouse.z),fabsf(anchor.x-mouse.x),fabsf(anchor.z-mouse.z)};
                for(auto& e:g.all)if(available(e)&&box.has(at(e))&&!picked(e.id))selected.push_back(e.id);
            }
        }
    }
    void advance(float delta){
        if(paused||sortie.done())return;
        V d={float(held('D')-held('A')),float(held('S')-held('W'))};
        v.center+=d*(v.span*.68f*delta);v.adjust();v.zoomStep(delta);
        notice-=delta;
        elapsed+=delta*(fast?2.f:1.f);
        while(elapsed>=dt&&!sortie.done()){
            elapsed-=dt;
            int before=sortie.arrived;sortie.step();
            if(before!=sortie.arrived)alert("Reinforcements arrived. Press R to select reserves.");
            selected.erase(std::remove_if(selected.begin(),selected.end(),
                [&](int id){return !g.get(id);}),selected.end());
        }
    }
    void ui(){
        buttons.clear();
        Canvas c(r);auto dc=c.dc;
        dc->BeginDraw();
        float w=v.w,h=v.h,cx=w*.5f;
        auto button=[&](Rect box,int code,const string& caption,unsigned rgb=white,bool lit=false){
            buttons.push_back({box,code});
            bool hover=box.has(mouse);
            c.box(box,lit?rgb:hover?0x2e4759:0x193243);
            if(!lit)c.box({box.x,box.y,box.w,2},rgb,.65f);
            c.label(box,caption,15,lit?deep:rgb,1,true);
        };
        for(auto& e:g.all)if(e.active()&&(!e.side||g.seen(e,0)==2)){
            V p=at(e);float scale=max(8.f,v.scale()*e.type().size);
            if(picked(e.id)){
                dc->DrawEllipse({{p.x,p.z},scale*1.24f,scale*1.24f*v.pitch},c.color(blue),2);
                V last=p;
                for(auto& o:e.orders){
                    V next=at(o.p);
                    c.line(last,next,gold,1.5f,.67f);
                    dc->FillEllipse({{next.x,next.z},3,3},c.color(gold));
                    last=next;
                }
            }
            if(e.hp<e.type().hp||picked(e.id)||e.k==HQ||e.side){
                float width=e.k==HQ?56.f:22.f;
                c.box({p.x-width/2-1,p.z-scale-10,width+2,5},deep);
                c.box({p.x-width/2,p.z-scale-9,width*clamp(e.hp/e.type().hp,0.f,1.f),3},tint(e.side));
            }
        }
        for(int i=0;i<3;++i){
            const auto& b=g.beacons[i];V p=at(b.p);
            float radius=Beacon::radius*v.scale();unsigned rgb=tint(b.owner);
            dc->DrawEllipse({{p.x,p.z},radius,radius*v.pitch},c.color(rgb,.91f),2);
            V pin=p-V{0,radius*v.pitch};
            dc->FillEllipse({{pin.x,pin.z},15,15},c.color(deep));
            dc->DrawEllipse({{pin.x,pin.z},15,15},c.color(rgb),2);
            c.label({pin.x-15,pin.z-15,30,30},string(1,char('A'+i)),16,rgb,1,true);
            if(fabsf(b.claim)>0&&fabsf(b.claim)<1){
                c.box({pin.x-19,pin.z+19,38,5},deep);
                c.box({pin.x-18,pin.z+20,36*fabsf(b.claim),3},tint(b.claim<0),1);
            }
        }
        if(!sortie.done()){
            // Both command locations are public objectives. HP and models
            // still depend on visual contact.
            V enemy=at(sortie.home[1]);
            c.box({enemy.x-55,enemy.z-68,110,23},deep,.91f);
            c.label({enemy.x-55,enemy.z-68,110,23},"Enemy HQ",13,red,1,true);
            auto* target=g.find(1,HQ);
            if(target&&g.seen(*target,0)!=2){
                dc->DrawEllipse({{enemy.x,enemy.z},18,18},c.color(red),2);
                c.line(enemy-V{25,0},enemy+V{25,0},red);
                c.line(enemy-V{0,25},enemy+V{0,25},red);
            }
        }
        if(drag==1){
            Rect b={min(anchor.x,mouse.x),min(anchor.z,mouse.z),fabsf(mouse.x-anchor.x),fabsf(mouse.z-anchor.z)};
            c.box(b,blue,.13f);dc->DrawRectangle(b.box(),c.color(blue),1);
        }
        c.box({0,0,w,66},deep,.98f);
        c.label({24,7,285,20},"EMPIRES   /   FIELD COMMAND",13,gold,0,true);
        c.label({24,26,285,34},g.nav.name(),22,white,0,true);
        for(int s:{0,1}){
            float x=cx+(s?64.f:-234.f);
            c.label({x,3,170,22},s?"DEFENDERS":"YOUR ARMY",12,tint(s),1,true);
            c.label({x,21,170,39},scoreText(sortie.score[s]),26,tint(s),1,true);
        }
        c.label({cx-57,4,114,57},duration(Sortie::limit-g.ticks),25,white,1,true);
        string arrival=sortie.arrived<Sortie::waves?
            "Next wave   "+duration(sortie.arrived*Sortie::spacing-g.ticks):"Final wave";
        c.label({w-390,0,148,66},arrival,15,mute,2);
        button({w-228,14,73,38},Speed,fast?"2x    T":"1x    T",gold,fast);
        button({w-148,14,126,38},Pause,"Pause    Space");
        if(!compact){
            c.box({0,h-164,w,164},deep,.98f);
            c.label({21,h-159,125,37},"SQUADS",14,white,0,true);
            struct Slot {Kind kind;const char* title;};
            const Slot slots[]={{Raider,"Raider"},{Tank,"Tank"},{Arty,"Artillery"},{Truck,"Flak"},
                                {Gunship,"Gunship"},{ShieldPack,"Shield"},{Vanguard,"Vanguard"}};
            float stride=(w-145)/7;
            for(int i=0;i<7;++i){
                int n=0,members=0;
                for(auto& e:g.all)if(available(e)&&e.k==slots[i].kind){
                    ++n;if(picked(e.id))++members;
                }
                Rect b={129+stride*i,h-156,stride-7,32};
                if(n)button(b,Unit+slots[i].kind,string(slots[i].title)+"    "+num(n),members?blue:white,members==n);
                else c.label(b,string(slots[i].title)+"    -",14,0x5e778a,1);
            }
            c.label({21,h-113,172,30},num(int(selected.size()))+" SELECTED",14,blue,0,true);
            button({20,h-78,99,38},All,"All   Q");
            button({125,h-78,119,38},Reserves,"Reserves   R");
            float col=(w-312)/10.f;
            for(int i=0;i<3;++i){
                auto& b=g.beacons[i];
                c.label({265+col*i,h-113,col-5,30},b.contested?"Contested":
                        b.owner<0?"Open":b.owner?"Rival":"Held",13,tint(b.owner),1);
                button({265+col*i,h-78,col-5,38},Post+i,"Post "+string(1,char('A'+i))+"   "+num(i+1),tint(b.owner));
            }
            float x=284+col*3;
            button({x,h-78,col-5,38},Stop,"Stop  X");
            button({x+col,h-78,col-5,38},Brace,"Guard  F2");
            button({x+2*col,h-78,col-5,38},Push,"Attack  F3");
            button({x+3*col,h-78,col-5,38},Focus,"Focus   F");
            button({x+4*col,h-78,col-5,38},Overview,"Map  M");
            c.label({x,h-113,w-x-18,30},"Right-click to move or attack. Shift queues orders.",14,mute);
            string tip="Drag to select    /    WASD or right-drag to pan    /    Wheel to zoom    /    H to hide controls";
            for(auto& b:buttons)if(b.box.has(mouse)){
                if(b.code>=Post&&b.code<Post+3)tip="Send your selection to this post. Ground troops capture it. Aircraft provide cover.";
                if(b.code>=Unit)tip=spec[b.code-Unit].hint;
                if(b.code==Brace)tip="Defensive stance reduces incoming hull damage by 10%.";
                if(b.code==Push)tip="Attack stance increases weapon damage.";
            }
            c.label({20,h-35,w-260,30},tip,14,mute);
            c.label({w-265,h-35,245,30},"+1 per post each second",14,gold,2,true);
            // Keep the return-to-HQ action visible even when the camera is far away.
            button({x+5*col,h-78,2*col-5,38},Base,g.find(0,Depot)?"Repair at HQ":"Fall back",blue);
        }
        if(notice>0&&!paused&&!sortie.done()){
            c.box({cx-290,75,580,34},deep,.94f);c.label({cx-288,75,576,34},message,16,gold,1);
        }
        if(!paused&&!sortie.done()&&!drag&&mouse.z>105&&mouse.z<h-135){
            auto* unit=nearest(0);
            if(!unit)unit=nearest(1);
            if(unit){
                float x=clamp(mouse.x+22,5.f,w-303);
                c.box({x,mouse.z-37,298,62},deep,.95f);
                c.label({x+11,mouse.z-34,275,26},string(unit->title())+"   /   "+num(int(unit->hp))+" HP",15,tint(unit->side),0,true);
                c.label({x+11,mouse.z-10,275,27},unit->type().hint,13,mute);
            }
        }
        if(paused||sortie.done()){
            float y=h/2-182,x=cx-324;
            bool result=sortie.done();
            unsigned accent=result?tint(g.winner):gold;
            c.box({0,0,w,h},deep,.54f);
            c.box({x,y,648,364},deep,.99f);c.box({x,y,648,4},accent);
            c.label({x+34,y+23,584,26},result?"EMPIRES    /    AFTER ACTION":
                "FIELD COMMAND    /    "+string(g.nav.name()),14,accent,0,true);
            c.label({x+34,y+54,584,50},result?(sortie.won()?"Province secured":"Assault repelled"):
                briefing?"Control the outposts":"Battle paused",34,white,0,true);
            auto row=[&](int n,const string& s,unsigned color=mute){
                c.label({x+34,y+112+31.f*n,584,30},s,17,color);
            };
            if(result){
                row(0,g.result,white);
                row(1,"Your score    "+scoreText(sortie.score[0])+"     /     Defender score    "+scoreText(sortie.score[1]));
                row(2,"Surviving army strength    "+num(sortie.remaining(0))+"%",blue);
                row(3,"Defender losses    "+num(100-sortie.remaining(1))+"%",red);
                button({x+34,y+285,580,48},Confirm,"Return to Empires    Enter",accent,true);
            }else{
                row(0,"Score more in four minutes, or destroy the enemy HQ.",white);
                row(1,"Each post earns one point per second. Defenders win ties.");
                row(2,"Pick a squad. Press 1, 2 or 3 to capture A, B or C with ground units.");
                row(3,"Five waves, 45 seconds apart. Both sides keep 35% in reserve.");
                row(4,"Forces   "+num(sortie.mission.attack)+" vs "+num(sortie.mission.defense)+
                    "      /      Technology   "+num(sortie.mission.tech)+"      /      Q selects all",blue);
                button({x+34,y+285,269,48},Withdraw,"Leave without resolving");
                button({x+316,y+285,298,48},Begin,briefing?"Take command    Enter":"Resume    Enter",gold,true);
            }
        }
        check(dc->EndDraw());
    }
    void draw(const char* file=nullptr,bool test=false){
        r.draw(g,v,g.time,false,{},true,elapsed);
        ui();
        if(file)r.save(file);
        check(r.swap->Present(test?0:1,0));
    }
};

LRESULT CALLBACK receive(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp){
    auto* a=reinterpret_cast<Field*>(GetWindowLongPtrW(hwnd,GWLP_USERDATA));
    if(!a)return DefWindowProcW(hwnd,msg,wp,lp);
    auto pointer=[&](){a->move(V{float(GET_X_LPARAM(lp)),float(GET_Y_LPARAM(lp))}/a->r.dpi);};
    switch(msg){
    case WM_ERASEBKGND:return 1;
    case WM_GETMINMAXINFO:reinterpret_cast<MINMAXINFO*>(lp)->ptMinTrackSize={960,624};return 0;
    case WM_KILLFOCUS:a->paused=true;a->clearDrag();return 0;
    case WM_MOUSEMOVE:pointer();return 0;
    case WM_CAPTURECHANGED:a->clearDrag();return 0;
    case WM_MOUSEWHEEL:{
        if(a->paused||a->sortie.done())return 0;
        POINT p{GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};
        ScreenToClient(hwnd,&p);
        a->v.wheelPixel=V{float(p.x),float(p.y)}/a->r.dpi;
        float base=a->v.targetSpan?a->v.targetSpan:a->v.span;
        a->v.targetSpan=clamp(base*powf(.84f,GET_WHEEL_DELTA_WPARAM(wp)/120.f),14.f,174.f);
        return 0;}
    case WM_LBUTTONDBLCLK:case WM_LBUTTONDOWN:case WM_RBUTTONDOWN:
        pointer();SetCapture(hwnd);
        a->down(msg==WM_RBUTTONDOWN?2:msg==WM_LBUTTONDBLCLK?4:1);
        return 0;
    case WM_LBUTTONUP:case WM_RBUTTONUP:
        pointer();a->up(msg==WM_LBUTTONUP?1:2,(wp&MK_SHIFT)!=0);
        if(GetCapture()==hwnd)ReleaseCapture();
        return 0;
    case WM_KEYDOWN:if(!(lp&(1LL<<30)))a->key(int(wp));return 0;
    case WM_CLOSE:
        if(a->sortie.done())a->finished=true;
        else a->cancelled=true;
        return 0;
    case WM_DESTROY:PostQuitMessage(0);return 0;
    }
    return DefWindowProcW(hwnd,msg,wp,lp);
}

void ensure(bool condition){
    if(!condition)throw std::runtime_error("Theater verification failed");
}
void exercise(Field& a,bool shots){
    auto draw=[&](const char* file){a.draw(shots?file:nullptr,true);};
    draw("briefing.bmp");ensure(a.paused&&!a.selected.empty());
    a.key(VK_RETURN);a.key('2');
    auto* tank=a.g.find(0,Tank);
    ensure(tank&&!tank->orders.empty()&&tank->orders.front().beacon==1);
    a.key(VK_F2);ensure(tank->stance==Stance::Defense);
    a.key('X');ensure(tank->orders.empty());
    a.move(a.at(*tank));a.down(1);a.up(1,false);
    ensure(a.selected.size()==1);
    a.move(a.at(a.sortie.post[0]));a.down(2);a.up(2,false);
    ensure(!a.g.get(a.selected[0])->orders.empty());
    a.key('T');ensure(a.fast);a.key('T');ensure(!a.fast);
    a.key('Q');a.key('1');a.key(VK_SPACE);a.advance(.1f);
    ensure(!a.g.ticks&&a.paused);
    a.key(VK_SPACE);draw("orders.bmp");
    ensure(a.r.batches[Tank].size()>=2);
    while(!a.sortie.done()){
        a.sortie.step(true);
        if(a.g.ticks==240)draw("battle.bmp");
    }
    ensure(a.sortie.remaining(0)>=0&&a.sortie.remaining(1)<=100);
    draw("result.bmp");a.key(VK_RETURN);ensure(a.finished);
}
int run(HINSTANCE instance,int show,const fs::path& dir,bool verify,bool shots,bool abort){
    auto field=std::make_unique<Field>(Mission::read(dir));
    auto& a=*field;
    WNDCLASSW wc{};wc.style=CS_DBLCLKS;wc.hInstance=instance;wc.lpfnWndProc=receive;
    wc.hIcon=LoadIconW(instance,MAKEINTRESOURCEW(1));
    wc.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));
    wc.lpszClassName=L"AbnerEmpiresField";
    if(!RegisterClassW(&wc))throw std::runtime_error("Cannot register the field display.");
    RECT work{};SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0);
    int w=min(1560L,work.right-work.left-24),h=min(954L,work.bottom-work.top-24);
    a.window=CreateWindowExW(0,wc.lpszClassName,L"Abner Empires   /   Field command",WS_OVERLAPPEDWINDOW,
        work.left+(work.right-work.left-w)/2,work.top+(work.bottom-work.top-h)/2,w,h,nullptr,nullptr,instance,nullptr);
    if(!a.window)throw std::runtime_error("Cannot open the battlefield.");
    a.r.init(a.window,a.g);
    SetWindowLongPtrW(a.window,GWLP_USERDATA,LONG_PTR(&a));
    auto resize=[&](){
        RECT rect{};GetClientRect(a.window,&rect);a.r.resize(rect.right,rect.bottom,a.v);
    };
    resize();a.overview();
    if(verify){
        if(abort){
            a.draw(nullptr,true);
            a.action(Field::Withdraw);
            ensure(a.cancelled&&!a.finished);
        }else exercise(a,shots);
    }else{
        ShowWindow(a.window,show);
        UpdateWindow(a.window);
        using Clock=std::chrono::steady_clock;
        auto before=Clock::now();
        for(;;){
            MSG msg;
            while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){
                if(msg.message==WM_QUIT)return 2;
                TranslateMessage(&msg);DispatchMessageW(&msg);
            }
            if(a.cancelled||a.finished)break;
            if(IsIconic(a.window)){WaitMessage();before=Clock::now();continue;}
            resize();
            auto now=Clock::now();
            a.advance(min(.15f,std::chrono::duration<float>(now-before).count()));before=now;
            a.draw();
            if(a.paused||a.sortie.done()){
                MsgWaitForMultipleObjects(0,nullptr,FALSE,80,QS_ALLINPUT);before=Clock::now();
            }
        }
    }
    if(!a.finished||!a.sortie.done())return 2;
    a.sortie.commit(dir);
    return 0;
}
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR,int show){
    int count=0;
    LPWSTR* args=CommandLineToArgvW(GetCommandLineW(),&count);
    if(!args)return 1;
    std::wstring flag=count>1?args[1]:L"";
    bool shots=flag==L"--screens",abort=flag==L"--abort";
    bool verify=shots||abort||flag==L"--verify";
    auto dir=std::filesystem::path(args[count-1]);LocalFree(args);
    if(count!=(verify?3:2))return 1;
    SetProcessDPIAware();
    HRESULT initialized=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
    int result=1;
    try{
        result=theater::run(instance,show,dir,verify,shots,abort);
    }catch(const std::exception& ex){
        if(!verify)MessageBoxA(nullptr,ex.what(),"Abner Empires",MB_OK|MB_ICONERROR);
    }
    if(SUCCEEDED(initialized))CoUninitialize();
    return result;
}
