#include "atlas.h"
#include "minis.h"
#include <wrl/client.h>
#include <windowsx.h>
#include <wincodec.h>
#include <shlobj.h>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <cmath>
#include <stdexcept>
#include <tuple>
#include <utility>
#include <iterator>
namespace empire {
namespace fs=std::filesystem;
using Microsoft::WRL::ComPtr;
using std::min;
using std::max;
using std::clamp;
using std::to_string;
using std::string;
using Pt=D2D1_POINT_2F;
using Fn=std::function<void()>;
using Color=unsigned;
constexpr Color bg=0x081923,navy=0x0e242d,slate=0x14333c,ed=0x33505a,ink=0x071f28,paper=0xf6f2df,
    muted=0xa6bec2,gold=0xf1c579,mint=0x79e6c4,red=0xff8b7b;
constexpr float pi=3.14159265f;
static string num(int n){return to_string(n);}
static string cities(int n){return num(n)+(n==1?" city":" cities");}
static string sign(int n){return (n>=0?"+":"")+num(n);}
static void ok(HRESULT hr){if(FAILED(hr))throw std::runtime_error("Unable to initialize or draw the map.");}
struct Rect{
    float x,y,w,h;
    D2D1_RECT_F area()const{return {x,y,x+w,y+h};}
    bool has(Pt p)const{return p.x>=x&&p.x<x+w&&p.y>=y&&p.y<y+h;}
};
struct Hit {Rect rect;Fn fn;string tip;};
enum Page { Home, Setup, Map, Pass, Finished };
enum Panel { None, Guide, Industry, Study, Foreign, Domestic, Goals, Archives, Conflict, Pause, Cities, Labor, Overwrite, Train, Roster };
struct Client {
    HWND hwnd=nullptr;
    ComPtr<ID2D1Factory> factory;
    ComPtr<IDWriteFactory> fonts;
    ComPtr<ID2D1HwndRenderTarget> window;
    ComPtr<ID2D1SolidColorBrush> brush;
    ID2D1RenderTarget* rt=nullptr;
    std::map<int,ComPtr<IDWriteTextFormat>> styles;
    std::vector<Hit> hits;
    fs::path root,folder;
    float scale=1,dx=0,dy=0,time=0;
    Camera cam;
    Transit transit;
    float wheelTarget=0;
    Pt wheelAnchor{};
    int newest=-1;
    void arrival();
    void wheel(float f,Pt p);
    void tickZoom();
    void detailsAt(int hovered);
    Pt mouse{-100,-100},down{},last{};
    int drag=0;bool moved=false,testing=false,hidden=false,overview=false,haveSave=false;
    World w;
    int selection=-1,target=-1,rival=1,guide=0,climate=0,players=4,humans=1,skill=1,seed=51703,founder=0;
    int mapSize=1,detachment=-1,rosterPage=0,cityPage=0;
    bool teams=false;
    Page page=Home;Panel panel=None;
    string message;ULONGLONG expires=0;
    std::ofstream report;
    void toast(string text){message=std::move(text);expires=GetTickCount64()+4400;}
    ~Client(){
        releaseMinis();releaseAtlas();
        if(hwnd&&IsWindow(hwnd)){
            SetWindowLongPtr(hwnd,GWLP_USERDATA,0);
            DestroyWindow(hwnd);
        }
    }
    void init(){
        ok(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED,factory.GetAddressOf()));
        ok(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED,__uuidof(IDWriteFactory),reinterpret_cast<IUnknown**>(fonts.GetAddressOf())));
        WCHAR file[32768]{};GetModuleFileNameW(nullptr,file,DWORD(std::size(file)));root=fs::path(file).parent_path();
        if(testing)folder=fs::current_path()/L"empire-qa";
        else{
            PWSTR dir=nullptr;ok(SHGetKnownFolderPath(FOLDERID_LocalAppData,0,nullptr,&dir));
            folder=fs::path(dir)/L"Abner Empires";CoTaskMemFree(dir);
        }
        fs::create_directories(folder);
        haveSave=fs::exists(readPath(false));
        if(testing)report.open(folder/"report.txt");
        else seed=10000+int(GetTickCount64()%90000);
        preview();
    }
    std::wstring autosave()const{return (folder/L"campaign-v2.sav").wstring();}
    std::wstring manual()const{return (folder/L"archive-v2.sav").wstring();}
    std::wstring readPath(bool archive)const{
        auto path=archive?manual():autosave();
        return fs::exists(path)?path:(folder/(archive?L"archive.sav":L"campaign.sav")).wstring();
    }
    void preview(){start(w,seed,climate,players,humans,teams,skill,mapSize);founder%=players;w.active=w.first=founder;}
    void size(){
        RECT r{};GetClientRect(hwnd,&r);
        UINT width=max(1L,r.right),height=max(1L,r.bottom);
        scale=min(width/1440.f,height/900.f);dx=(width-1440*scale)*.5f;dy=(height-900*scale)*.5f;
        if(window)window->Resize({width,height});
    }
    void render(){
        if(!window){
            RECT r{};GetClientRect(hwnd,&r);
            ok(factory->CreateHwndRenderTarget(D2D1::RenderTargetProperties(),D2D1::HwndRenderTargetProperties(hwnd,{UINT(r.right),UINT(r.bottom)}),&window));
            window->SetDpi(96,96);size();
        }
        rt=window.Get();rt->BeginDraw();
        rt->SetTransform(D2D1::Matrix3x2F(scale,0,0,scale,dx,dy));rt->Clear(D2D1::ColorF(bg));
        paint();
        if(rt->EndDraw()==D2DERR_RECREATE_TARGET){releaseMinis();releaseAtlas();window.Reset();brush.Reset();}
    }
    auto pen(Color c,float alpha=1){
        brush->SetColor(D2D1::ColorF(c,alpha));return brush.Get();
    }
    void box(Rect r,Color color,float a=1){rt->FillRectangle(r.area(),pen(color,a));}
    void line(float x,float y,float u,float v,Color c=ed,float thick=1,float a=1){
        rt->DrawLine({x,y},{u,v},pen(c,a),thick);
    }
    void border(Rect r,Color c=ed,float t=1){rt->DrawRectangle(r.area(),pen(c),t);}
    void dot(float x,float y,float radius,Color c,float thick=0,float a=1){
        if(thick)rt->DrawEllipse({{x,y},radius,radius},pen(c,a),thick);
        else rt->FillEllipse({{x,y},radius,radius},pen(c,a));
    }
    void text(float x,float y,float width,const string& s,int sz=17,Color c=paper,int style=0,int align=0,float height=0){
        if(s.empty())return;
        bool wrap=height>0;
        auto& format=styles[sz*100+style*10+align*2+wrap];
        if(!format){
            ok(fonts->CreateTextFormat(style==2?L"Georgia":style==3?L"Consolas":L"Segoe UI",nullptr,
                style==1?DWRITE_FONT_WEIGHT_SEMI_BOLD:DWRITE_FONT_WEIGHT_NORMAL,DWRITE_FONT_STYLE_NORMAL,
                DWRITE_FONT_STRETCH_NORMAL,float(sz),L"en-US",&format));
            format->SetWordWrapping(wrap?DWRITE_WORD_WRAPPING_WRAP:DWRITE_WORD_WRAPPING_NO_WRAP);
            format->SetTextAlignment(align==0?DWRITE_TEXT_ALIGNMENT_LEADING:align==1?DWRITE_TEXT_ALIGNMENT_CENTER:DWRITE_TEXT_ALIGNMENT_TRAILING);
            format->SetParagraphAlignment(wrap?DWRITE_PARAGRAPH_ALIGNMENT_NEAR:DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        }
        WCHAR u[1024];int n=MultiByteToWideChar(CP_UTF8,0,s.data(),int(s.size()),u,int(std::size(u)));
        if(!wrap){height=sz*1.65f;y-=height/2;}
        rt->DrawText(u,n,format.Get(),{x,y,x+width,y+height},pen(c),D2D1_DRAW_TEXT_OPTIONS_CLIP);
    }
    void motif(float x,float y,float r,Color color){
        dot(x,y,r*.73f,color,1);dot(x,y,r*.56f,color,1);
        for(int i=0;i<8;++i){
            float a=pi*i*.25f,u=cosf(a),v=sinf(a),d=i%2?.69f:1.f;
            for(float k:{-.105f,.105f})line(x+d*u*r,y+d*v*r,x+k*v*r,y-k*u*r,color,1.45f);
        }
        dot(x,y,3,color);
    }
    void meter(float x,float y,float width,int value,int total,Color c=gold){
        box({x,y,width,5},ed);box({x,y,width*clamp(value/float(max(1,total)),0.f,1.f),5},c);
    }
    void button(Rect r,const string& label,Fn fn,int kind=0,const string& hint="",int size=16){
        bool hot=r.has(mouse)&&bool(fn);
        Color fill=kind==1?(hot?0xffdb96:gold):hot?0x27515a:kind==2?0x194440:navy;
        box(r,fill);border(r,kind==1?gold:hot?paper:kind==2?mint:ed);
        text(r.x+5,r.y+r.h/2,r.w-10,label,size,!fn?0x84999e:kind==1?ink:kind==2?mint:paper,1,1);
        hits.push_back({r,std::move(fn),hint});
    }
    void action(Rect r,string label,Action a,int i,int j=0,int kind=0,string tip=""){
        auto why=check(w,a,i,j,detachment);
        Fn fn;
        if(why.empty())fn=[=]{order(a,i,j);};
        button(r,label,fn,fn?kind:0,fn?tip:why,15);
    }
    void paint();
    void mainMenu();
    void board();
    void inspector();
    void selectKind(int k);
    void nextUnit(int k);
    void roster();
    void trainPanel();
    void mapOrders(int hovered);
    float worldWidth()const{return (w.cols+.5f)*1.732051f;}
    float worldHeight()const{return (w.rows-1)*1.5f+2;}
    float fit()const{return min((hidden?1410.f:1068.f)/worldWidth(),640.f/worldHeight());}
    void popup();
    void tutorial();
    void policies();
    void projectsPanel();
    void studies();
    void relations();
    void milestones();
    void fightPanel();
    void gameOver();
    void focus(int i);
    void adjust();
    void zoom(float factor,Pt p);
    void mapToggle();
    void detail();
    void order(Action a,int i,int j);
    void engage(int j);
    void saveTurn();
    void open(bool archive);
    void endTurn();
    void enter();
    void show(Panel p);
    void key(int key);
    void click(Pt p,bool right=false);
    void commandBattle(bool skip=false);
    void photo(const wchar_t* name);
    int verify();
};
}
namespace empire {
constexpr const char* jobs[]={"Balanced","Farmers","Engineers","Scholars","Artists"};
constexpr const char* climates[]={"Temperate","Arid","Polar"};
constexpr const char* skillNames[]={"Easy","Standard","Hard"};
constexpr const char* eras[]={"Founding","Agrarian","Classical","Industrial","Orbital","Stellar"};

void Client::paint(){
    time=GetTickCount64()*.001f;
    hits.clear();
    ok(rt->CreateSolidColorBrush(D2D1::ColorF(bg),brush.ReleaseAndGetAddressOf()));
    rt->PushAxisAlignedClip({0,0,1440,900},D2D1_ANTIALIAS_MODE_ALIASED);
    if(page==Home||page==Setup)mainMenu();
    else if(page==Pass){
        int s=w.active;
        box({0,0,1440,900},bg);
        motif(720,272,57,colors[s]);
        text(0,380,1440,"P A S S    T H E    C O M M A N D",17,gold,1,1);
        text(0,450,1440,nations[s],52,paper,2,1);
        text(0,512,1440,"Player "+num(w.seat(s)+1)+"    /    Round "+num(w.round)+(w.teams?"    /    Allied command":""),19,muted,0,1);
        button({548,590,344,60},"Reveal map      Enter",[&]{enter();},1);
    }else if(page==Finished)gameOver();
    else board();
    if(panel!=None)popup();
    if(GetTickCount64()<expires&&!message.empty()){
        box({290,22,860,48},bg);border({290,22,860,48},gold);
        text(300,46,840,message,17,gold,1,1);
    }
    for(auto it=hits.rbegin();it!=hits.rend();++it)if(it->rect.has(mouse)){
        if(!it->tip.empty()&&!drag){
            float x=clamp(mouse.x-177,10.f,1050.f),y=mouse.y>100?mouse.y-89:mouse.y+30;
            box({x,y,374,66},ink);border({x,y,374,66},ed);
            text(x+14,y+11,348,it->tip,15,paper,0,0,48);
        }break;
    }
    rt->PopAxisAlignedClip();
}
void Client::mainMenu(){
    bool setup=page==Setup;
    Camera c=setup?Camera{605,202,23.5f}:Camera{0,0,83};
    if(setup){
        float r=min(815/worldWidth(),484/worldHeight());
        c={963.5f-worldWidth()*r/2+.866f*r,425-worldHeight()*r/2+r,r};
    }else{
        auto home=center(c,w.home(0));
        c.x+=899-home.x+11*sinf(time*.07f);c.y+=412-home.y;c.r=83;
    }
    if(!setup){
        drawAtlas(rt,fonts.Get(),w,c,-1,-1,-1,time);
        drawMinis(rt,fonts.Get(),w,c,-1,-1,-1,time);
        for(int i=0;i<80;++i)box({(float)i*12,0,12.1f,900},bg,clamp((83-i)/49.f,0.f,.98f));
        for(int i=0;i<45;++i)box({0,900-4.f*(i+1),1440,4.1f},bg,(45-i)*.016f);
        border({26,25,1388,850},0x867d5f);
        motif(112,132,44,gold);line(187,132,384,132,gold);
        text(190,107,315,"A  B  N  E  R",20,gold,1);
        text(190,156,340,"A strategy game in six ages",16,muted);
        text(74,275,560,"EMPIRES",101,paper,2);
        text(81,366,411,"From a single harbor to a colony among the stars.",26,paper,2,0,94);
        float y=506;
        if(haveSave){button({82,y,365,57},"Continue campaign",[&]{open(false);},1,"",18);y+=70;}
        button({82,y,365,57},"New campaign",[&]{page=Setup;},haveSave?0:1,"",18);
        button({82,y+71,176,47},"Field guide",[&]{show(Guide);});
        button({271,y+71,176,47},"Load archive",fs::exists(readPath(true))?Fn([&]{open(true);}):Fn{});
        button({82,780,122,41},"Exit",[&]{PostQuitMessage(0);});
        text(230,800,291,"WINDOWS   /   v1.1.0",14,muted,3);
        text(1060,831,310,"ATLAS    /    "+num(seed),15,paper,3,2);
        return;
    }
    box({0,0,1440,900},bg);
    motif(84,79,30,gold);text(142,78,715,"Found a civilization",41,paper,2);
    button({1228,55,148,44},"Back    Esc",[&]{page=Home;});
    line(64,141,1376,141);box({64,177,449,538},navy);
    float y=211;
    auto row=[&](string label,string value,Fn fn){
        text(90,y,162,label,17,muted,1);button({254,y-24,229,49},value+"     >",std::move(fn));
        y+=57;
    };
    row("World size",string(sizes[mapSize])+"    "+num(w.cols)+" × "+num(w.rows),[&]{mapSize=(mapSize+1)%3;preview();});
    row("Geography",climates[climate],[&]{climate=(climate+1)%3;preview();});
    row("World seed",num(seed),[&]{seed=10000+(seed*241+143)%90000;preview();});
    row("Format",teams?"Two allied pairs":num(players)+" independent",[&]{
        if(teams){players=2;teams=false;}else if(players==4)teams=true;else ++players;
        humans=min(humans,players);preview();
    });
    row("Local players",humans==1?"Single player":num(humans)+" hotseat",[&]{humans=humans%players+1;preview();});
    row("Rival skill",skillNames[skill],[&]{skill=(skill+1)%3;preview();});
    text(90,563,390,"Choose your starting nation",16,gold,1);
    const char* bonus[]={"Each city earns one extra credit per turn.","One extra food per city.","More production and one additional recruit.","Two extra science per city."};
    for(int s=0;s<players;++s){
        float x=90.f+s%2*203.f,v=602.f+s/2*53;
        Rect zone{x-4,v-20,191,42};
        box(zone,zone.has(mouse)?slate:bg);border(zone,s==founder?colors[s]:ed);
        dot(x+10,v,5,colors[s]);text(x+26,v,155,string(nations[s])+"  /  "+(w.human(s)?"P"+num(w.seat(s)+1):"AI"),16,paper,1);
        hits.push_back({zone,[=]{founder=s;preview();},bonus[s]});
    }
    rt->PushAxisAlignedClip({552,177,1375,673},D2D1_ANTIALIAS_MODE_ALIASED);
    drawAtlas(rt,fonts.Get(),w,c,-1,-1,-1,time);
    drawMinis(rt,fonts.Get(),w,c,-1,-1,-1,time);rt->PopAxisAlignedClip();
    border({552,177,823,496});
    text(552,701,827,num(w.cols*w.rows)+" HEXES     /     120 ROUNDS     /     SIX VICTORY PATHS",15,muted,3);
    text(65,763,832,teams?"Tideborn and Verdant face Dominion and Meridian. Partners share sight and victory. Each nation manages its own treasury.":"Each nation has its own treasury and victory goals. In hotseat games, pass the PC between players after each turn.",18,muted,0,0,89);
    button({994,766,381,67},"Begin campaign    Enter",[&]{if(haveSave)show(Overwrite);else{preview();enter();saveTurn();}},1,"",19);
}
void Client::adjust(){
    float right=hidden?1440.f:1098.f;
    if(overview)cam.r=fit();
    float ww=worldWidth()*cam.r,hh=worldHeight()*cam.r;
    cam.x=ww<right?(right-ww)/2+cam.r:clamp(cam.x,right-ww+cam.r,cam.r);
    float floorY=cam.r<=44?742.f:814.f;
    cam.y=hh<=floorY-82?(floorY+82-hh)/2+cam.r:clamp(cam.y,floorY-hh+cam.r,82+cam.r);
}
void Client::focus(int i){
    if(i<0)return;
    wheelTarget=0;selection=i;overview=false;target=-1;detachment=-1;
    cam={0,0,max(95.f,cam.r)};auto p=center(cam,i);
    cam.x=(hidden?720:550)-p.x;cam.y=448-p.y;adjust();
}
void Client::zoom(float f,Pt p){
    float rr=clamp(cam.r*f,fit(),380.f);
    cam.x=p.x+(cam.x-p.x)*rr/cam.r;cam.y=p.y+(cam.y-p.y)*rr/cam.r;
    cam.r=rr;overview=rr<=fit()+.01f;adjust();
}
void Client::detail(){
    int group=detachment;
    cam.r=cam.r>=290?95.f:310.f;focus(selection);detachment=group;
}
void Client::wheel(float f,Pt p){
    if(p.y<80||p.y>=817||p.x<0||p.x>=(hidden?1440:1098))return;
    wheelTarget=clamp((wheelTarget?wheelTarget:cam.r)*f,fit(),380.f);
    wheelAnchor=p;
}
void Client::tickZoom(){
    if(!wheelTarget||page!=Map||panel!=None||drag){wheelTarget=0;return;}
    float rr=cam.r+(wheelTarget-cam.r)*.52f;
    if(std::abs(wheelTarget-rr)<.35f){rr=wheelTarget;wheelTarget=0;}
    zoom(rr/cam.r,wheelAnchor);
}
void Client::mapToggle(){
    wheelTarget=0;
    if(overview){int group=detachment;cam.r=95;focus(selection);detachment=group;return;}
    overview=true;cam={0,0,fit()};adjust();
}
void Client::board(){
    int s=w.active;auto& c=w.civ[s];auto y=income(w,s);
    int hovered=pick(cam,mouse.x,mouse.y);if(!w.inside(hovered))hovered=-1;
    float width=hidden?1440.f:1098.f;
    rt->PushAxisAlignedClip({0,80,width,817},D2D1_ANTIALIAS_MODE_ALIASED);
    drawAtlas(rt,fonts.Get(),w,cam,s,selection,panel==None?hovered:-1,time);
    if(panel==None)mapOrders(hovered);
    drawMinis(rt,fonts.Get(),w,cam,s,selection,panel==None?hovered:-1,time,detachment,&transit);
    if(panel==None)detailsAt(hovered);
    rt->PopAxisAlignedClip();
    box({0,0,1440,80},bg);line(0,80,1440,80,ed);
    motif(41,39,24,colors[s]);text(80,31,163,nations[s],22,paper,2);
    text(80,57,180,string(eras[c.era])+" age",14,muted,1);
    int index=0;
    auto stat=[&](string name,string amount,Color col,string hint){
        float x=242+index++*139.f;line(x,19,x,61);
        text(x+15,25,120,name,13,muted,1);text(x+15,52,122,amount,18,col,1);
        hits.push_back({{x,4,139,68},nullptr,hint});
    };
    stat("CREDITS",num(c.money)+"  "+sign(y.money),gold,"Net each turn after upkeep. 1 credit per 6 supply. Tanks use 3, guns 2, other soldiers 1.");
    stat("ORE",num(c.ore)+"  "+sign(y.ore),paper,"Iron, foundries and highland cities supply construction and military stock.");
    stat("SCIENCE",sign(y.science),0x99dffc,"Research per turn across your cities. Open Research to change your goal.");
    stat("CULTURE",num(c.culture)+"  "+sign(y.culture),0xd5a9fd,"Spend culture on border influence or keep "+num(w.scaled(1300))+" to win.");
    stat("FAVOR",num(c.favor),mint,"Send aid and combine trade with peace to gain favor.");
    stat("ORDERS",num(w.ap)+" / "+num(actionCount(w,s)),w.ap?mint:red,"Each map or council action uses an order. Projects and research are free to assign.");
    button({1099,18,133,43},"Guide    ?",[&]{show(Guide);});
    button({1245,18,172,43},"Menu    Esc",[&]{show(Pause);});
    if(!hidden){
        box({1098,81,342,736},navy);line(1098,80,1098,817);
        inspector();
        const char* labels[]={"Cities     C","Research  R","Relations  D","Policies    P","Victory    V","Units      U"};
        const Panel dest[]={Cities,Study,Foreign,Domestic,Goals,Roster};
        for(int k=0;k<6;++k){
            auto item=dest[k];Rect nav=cam.r<=44?Rect{11+121.f*k,749,115,43}:Rect{18,100+49.f*k,130,42};
            button(nav,labels[k],[=]{show(item);},0,"",15);
        }
        int ready=0;
        for(auto& t:w.tiles)if(t.owner==s&&t.ready>=0)++ready;
        if(ready)button(cam.r<=44?Rect{737,749,118,43}:Rect{18,396,130,42},"New  "+num(ready)+"     N",[&]{arrival();},2,"Visit cities where troops or workers just finished training.");
        if(c.research>=0&&cam.r>44){
            auto& tech=techs[c.research];
            int eta=max(1,(scienceCost(w,c.research)-c.studied+y.science-1)/max(y.science,1));
            box({18,730,254,66},bg,.95f);border({18,730,254,66});
            text(32,754,157,tech.name,16,paper,1);
            text(188,754,69,num(eta)+" turns",14,mint,1,2);
            meter(32,775,224,c.studied,scienceCost(w,c.research),mint);
            hits.push_back({{18,730,254,66},[&]{show(Study);},"Change research. Progress carries over."});
        }
        if(cam.r>44&&cam.r<140&&hovered>=0&&hovered<N&&mouse.x>276&&mouse.x<width&&mouse.y>80&&mouse.y<817&&panel==None){
            auto& t=w.tiles[hovered];
            if(t.seen&(1<<s)){
                string info=terrainNames[t.terrain];
                if(t.resource)info+="  /  "+string(resourceNames[t.resource]);
                if(visible(w,s,hovered)){
                    int figure=pickFigure(t,cam,hovered,mouse.x,mouse.y);
                    if(figure>=0)info+="  /  "+num(troops(t,figure))+" "+(troops(t,figure)==1?singleNames[figure]:unitNames[figure]);
                    else if(t.army)info+="  /  "+num(t.army)+(t.army==1?" troop":" troops");
                    if(t.owner>=0)info+="  /  "+string(nations[t.owner]);
                    if(t.disaster)info+="  /  Disaster "+num(t.disaster);
                }else info+="  /  Unobserved";
                box({300,101,482,35},bg,.9f);
                text(303,118,476,info,15,paper,1,1);
            }
        }
    }
    button({width-222,749,42,43},"–",[=]{zoom(.8f,{width/2,450});});
    button({width-174,749,42,43},"+",[=]{zoom(1.25f,{width/2,450});});
    button({width-126,749,105,43},overview?"Return   M":"Atlas   M",[&]{mapToggle();});
    box({0,817,1440,83},bg);line(0,817,1440,817);
    text(23,843,174,"ROUND   "+num(w.round)+" / 120",16,gold,1);
    text(23,871,170,cities(towns(w,s))+"   "+num(land(w,s))+" hexes",15,muted);
    button({207,836,146,45},hidden?"Show   Space":"Hide   Space",[&]{hidden=!hidden;adjust();});
    auto& history=w.log[s];
    text(380,844,735,history.empty()?"":history.front(),16,paper,1);
    text(380,872,727,"Right-click to order     /     W worker     /     Z inspect     /     M atlas     /     H capital",15,muted);
    hits.push_back({{367,821,738,77},[&]{show(Archives);},"Open campaign journal"});
    button({1120,832,297,55},"End turn     Enter",[&]{endTurn();},1,"Build projects and science progress at the end of your turn.",18);
}
#include "field_panels.inl"
void Client::popup(){
    hits.clear();
    box({0,0,1440,900},0x020c13,.76f);
    box({188,93,1064,714},bg);border({188,93,1064,714});box({188,93,1064,3},gold);
    constexpr const char* titles[]={"","Field guide","City production","Research","Foreign relations","Domestic policy","Paths to victory","Campaign journal","Battle council","Campaign","Your cities","City jobs","Replace campaign?","Train units","Field roster"};
    text(229,154,793,titles[panel],34,paper,2);
    button({1084,131,129,42},"Back   Esc",[&]{panel=None;});
    line(228,201,1212,201);
    int s=w.active;
    switch(panel){
    case Industry:projectsPanel();break;
    case Train:trainPanel();break;
    case Roster:roster();break;
    case Study:studies();break;
    case Foreign:relations();break;
    case Domestic:policies();break;
    case Goals:milestones();break;
    case Guide:tutorial();break;
    case Conflict:fightPanel();break;
    case Cities:{
        int n=0;
        text(230,235,980,"Select a city to visit it. An idle city still gathers income and research.",18,muted);
        for(int i=0;i<N;++i)if(w.tiles[i].owner==s&&w.tiles[i].pop){
            auto& t=w.tiles[i];
            float x=230+497.f*(n%2),y=269+42.f*((n%20)/2);
            if(n>=cityPage*20&&n<(cityPage+1)*20)button({x,y,480,35},cityName(t)+"    /    Pop "+num(t.pop)+"    /    "+projects[t.project].name+
                (t.damage?"    /    Damaged":""),[=]{focus(i);panel=None;},t.project?0:2);
            ++n;
        }
        if(n>20){
            button({230,716,167,47},"Previous",cityPage?Fn([&]{--cityPage;}):Fn{});
            button({415,716,167,47},"Next",n>(cityPage+1)*20?Fn([&]{++cityPage;}):Fn{});
        }
        break;
    }
    case Archives:{
        auto& entries=w.log[s];for(int i=0;i<min(12,int(entries.size()));++i){
            float y=243+44.f*i;
            if(!(i%2))box({228,y-21,984,42},navy);
            text(249,y,940,entries[i],17,i<3?paper:muted);
        }
        break;
    }
    case Overwrite:
        text(230,275,959,"Starting a new world replaces the current autosave.",25,paper,2);
        text(230,338,902,"Your manual archive stays available. To keep the current turn, return to the menu and continue, then save an archive first.",19,muted,0,0,106);
        button({230,524,355,57},"Replace and begin",[&]{preview();enter();saveTurn();},1);
        break;
    case Labor:{
        auto& town=w.tiles[selection];
        int people=1+town.pop/4;
        auto q=num(people),b=num(2*people);
        string effects[]={"Standard food, work and income","+"+b+" food, -"+q+" work","+"+b+" work, -"+q+" food",
            "+"+b+" science, -"+q+" income","+"+b+" culture, -"+q+" income"};
        text(230,245,975,cityName(town)+"    /    "+num(town.pop)+" population    /    Spend one order to reassign residents.",19,muted);
        for(int i=0;i<5;++i){
            float y=300+i*74.f;
            if(town.jobs==i){
                box({230,y,277,54},slate);border({230,y,277,54},mint);
                text(230,y+27,277,jobs[i],17,mint,1,1);
            }else action({230,y,277,54},jobs[i],Workforce,selection,i);
            text(550,y+27,640,effects[i],19,paper);
        }
        text(230,713,955,"Every four residents add another specialist. Watch the food bar to avoid starvation.",17,gold);
        break;
    }
    case Pause:{
        text(232,244,927,"Round "+num(w.round)+"    /    Seed "+num(w.seed)+"    /    "+climates[w.climate]+"    /    "+skillNames[w.difficulty]+" rivals",18,muted,1);
        button({230,304,454,55},"Resume campaign",[&]{panel=None;},1);
        button({230,375,454,55},"Save manual archive    F5",[&]{toast(save(w,manual())?"Campaign archived.":"Could not save archive.");});
        button({230,446,454,55},"Load manual archive    F9",fs::exists(readPath(true))?Fn([&]{open(true);}):Fn{});
        button({230,517,454,55},"Campaign journal    J",[&]{show(Archives);});
        button({230,588,454,55},"Save and return to title",[&]{if(save(w,autosave())){haveSave=true;page=Home;panel=None;preview();}else toast("Save failed. Campaign still open.");});
        button({230,659,454,55},"Save and exit",[&]{SendMessage(hwnd,WM_CLOSE,0,0);});
        text(737,328,431,"A record of your reign",23,gold,2);
        text(737,373,424,"Empires autosaves after each handoff. A manual archive is separate and stays until you replace it. Loading an archive returns to that turn.",18,muted,0,0,166);
        text(737,598,424,"Local play    /    Abner Empires 1.1.0",16,mint,1);break;
    }
    default:break;
    }
}
void Client::projectsPanel(){
    auto& t=w.tiles[selection];
    text(230,229,979,cityName(t)+"    /    "+num(output(w,selection).work)+" work per turn    /    Switching projects discards work in progress.",17,muted);
    button({728,699,482,65},t.governor?"Governor on    /    Switch to manual":"Enable governor for idle construction",[&]{
        auto& local=w.tiles[selection];local.governor=!local.governor;
    },t.governor?2:0,"Automatically builds domestic projects. Never spends credits or replaces a chosen project.");
    for(int i=1;i<=Colony;++i){
        float x=229.f+499*((i-1)%2),y=261.f+73*((i-1)/2);
        if(i==Army){
            button({x,y,482,65},"Train workers and troops    T",[&]{show(Train);},1);continue;
        }
        auto& p=projects[i];Rect r{x,y,482,65};
        string why=check(w,Build,selection,i);
        bool active=t.project==i;
        bool able=why.empty()&&!active;
        box(r,active?0x154940:r.has(mouse)?slate:navy);
        if(able||active)box({x,y,3,65},active?mint:gold);
        text(x+17,y+19,218,p.name,17,able||active?paper:muted,1);
        text(x+212,y+19,255,active?"In production":t.has(i)?"Built":able?num(workCost(w,i))+" work":why,14,active?mint:able?gold:muted,1,2);
        text(x+17,y+44,454,p.effect,15,muted);
        hits.push_back({r,able?Fn([=]{order(Build,selection,i);}):Fn{},why});
    }
}
void Client::studies(){
    auto& c=w.civ[w.active];int rate=income(w,w.active).science;
    text(230,229,984,"Research   "+sign(rate)+" per turn     /     "+num(c.studied)+" saved     /     Change your focus without losing progress.",17,muted);
    for(int k=0;k<TechCount;++k){
        float x=229.f+499*(k%2),y=261.f+73*(k/2);Rect r{x,y,482,65};
        auto& item=techs[k];string why=check(w,Research,k);
        bool active=c.research==k,known=c.knows(k);
        box(r,active?0x154940:r.has(mouse)?slate:navy);box({x,y,3,65},active?mint:why.empty()?gold:ed);
        text(x+17,y+19,200,item.name,17,why.empty()?paper:muted,1);
        string eta=num(max(1,(scienceCost(w,k)-c.studied+rate-1)/rate))+" turns";
        text(x+196,y+19,269,known?"Discovered":active?"Active    /    "+eta:why.empty()?eta:why,14,active||known?mint:why.empty()?gold:muted,1,2);
        text(x+17,y+44,454,item.effect,15,muted);
        hits.push_back({r,why.empty()?Fn([=]{order(Research,k,0);}):Fn{},num(scienceCost(w,k))+" science"});
    }
}
void Client::policies(){
    int s=w.active;auto& c=w.civ[s];
    text(230,232,920,"Each change costs one order. Watch loyalty when taxes rise or housing fills.",17,muted);
    const char* bonus[]={"No modifier","+2 work per city","+2 culture per city","Army bonus, -2 loyalty","No belief","+2 food per city","+2 science per city","+2 credits per city","Lowest income / +3 loyalty","Balanced / +1 loyalty","Most income / -1 loyalty"};
    const char* taxes[]={"Low","Standard","High"};
    for(int k=0;k<3;++k){
        float y=292+150.f*k;
        text(230,y,946,k==0?"Government    /    Philosophy":k==1?"Beliefs    /    Writing":"Tax rate",19,gold,1);
        for(int i=0;i<(k==2?3:4);++i){
            float x=230+246.f*i;
            string label=k==0?governments[i]:k==1?beliefs[i]:taxes[i];
            Rect r{x,y+28,232,44};
            if(i==(k==0?c.govt:k==1?c.faith:c.tax)){
                box(r,slate);border(r,mint);text(x,y+50,232,label,17,mint,1,1);
            }else action(r,label,k==0?Government:k==1?Belief:Taxes,i);
            text(x,y+96,232,bonus[k*4+i],15,muted,0,1);
        }
    }
    text(230,746,970,"A full city loses 2 loyalty per turn. Residences and ramparts each offset 1. Unrest cuts yields below 35.",16,paper);
}
void Client::relations(){
    int s=w.active;
    int k=0;
    for(int i=0;i<w.players;++i)if(i!=s){
        button({229.f+331*k++,229,318,48},string(nations[i])+(w.ally(s,i)?"   /   Ally":!towns(w,i)?"   /   Defeated":w.links[i][s].offer?"   /   Offer":""),[=]{rival=i;},i==rival?2:0);
    }
    int r=rival;auto& p=w.links[s][r];
    text(230,326,744,string(nations[r])+"    /    "+(towns(w,r)?cities(towns(w,r)):"Defeated"),26,colors[r],2);
    text(966,326,239,"Opinion    "+sign(p.opinion),18,p.opinion<0?red:mint,1,2);
    text(230,374,977,"Trade   "+num(p.trade)+" turns      /      Peace   "+num(p.peace)+" turns      /      Embargo   "+num(p.embargo)+" turns      /      Intel   "+num(p.intel)+" turns",17,muted);
    const char* labels[]={"Trade route","Peace pact","Send aid    35 cr","Embargo","Spy    45 cr","Sabotage    55 cr"};
    const char* effects[]={"Earn income for 10 rounds. Attacking breaks the route.","Block attacks and conversion for 8 rounds.","Improve relations and earn 2 favor with a rival.","Halt trade for six rounds and lower opinion.","Reveal territory for 4 rounds and steal research.","Damage their capital and halve its current work."};
    for(int i=0;i<6;++i){
        float x=230+498.f*(i%2),y=422+94.f*(i/2);
        bool accept=i<2&&w.links[r][s].offer==i+1;
        action({x,y,479,44},(accept?"Accept    ":"")+string(labels[i]),Action(Trade+i),r,0,accept?1:0);
        text(x,y+65,482,effects[i],15,muted);
    }
    text(230,739,972,p.intel?"Intelligence    /    "+string(wins[w.civ[r].focus])+" ambition    /    "+num(w.civ[r].money)+" credits":
        "Active trade and peace with the same rival earn 1 favor per turn. Human partners accept proposals here.",16,gold);
}
void Client::milestones(){
    const string aims[]={"Take the last city of every opposing nation.","Hold 3 cities and bank "+num(w.scaled(2100))+" credits.","Discover Stellar physics and run 4 academies.",
        "Accumulate "+num(w.scaled(1300))+" culture.","Earn "+num(w.scaled(100))+" favor. Hold trade and peace with 2 rivals or all survivors.","Launch a station, found a lunar base, then finish a colony ship."};
    text(230,232,942,"Your progress    /    Any path wins for your team. Highest legacy score wins after 120 rounds.",17,muted);
    for(int i=0;i<6;++i){
        float y=284+70.f*i;int progress=goal(w,w.active,i);
        text(230,y,158,wins[i],20,paper,2);
        text(401,y,615,aims[i],16,muted);
        meter(1010,y-3,137,progress,100,mint);
        text(1148,y,62,num(progress)+"%",16,mint,3,2);
    }
    line(230,686,1210,686);
    for(int i=0;i<w.players;++i){
        float x=230+i*247.f;
        text(x,725,229,nations[i],17,colors[i],1);int best=0;
        for(int j=1;j<6;++j)if(goal(w,i,j)>goal(w,i,best))best=j;
        text(x,757,234,towns(w,i)?string(wins[best])+"   "+num(goal(w,i,best))+"%":"Defeated",16,muted);
    }
}
void Client::tutorial(){
    const char* headers[]={"Your first three turns","Reading the atlas","Building a nation","Treaties and beliefs","Winning a battle","Six ways to win","Workers and armies","Inspecting a tile"};
    const char* lines[][3]={
        {"Select your capital. Press B for Terraces or enable the governor to build automatically. Press R and choose Writing to unlock academies. Neither costs orders.",
        "Press 0 for all troops. Right-click a friendly border hex to march. Right-click adjacent open land to advance for 12 credits. Shift + right-click claims it with just one soldier.",
        "Select the new hex and fortify it, or march there from behind. Claim again. At least three hexes from any city, spend 45 credits and 5 ore to found a city."},
        {"Click a tile to inspect it. Colored borders mark ownership. Badges count each group. Dark terrain is remembered. Deep blue hides unexplored land. Writing unlocks surveys.",
        "Gold wheat feeds cities. Brown iron yields ore. Ruins earn culture. Violet crystals speed research. Nearby forests and hills boost work. Stripes mark a temporary disaster.",
        "Scroll to zoom. Drag to pan. Press M for the atlas, H for your capital and Space to hide the sidebar. C lists cities. J opens the journal. Esc closes a panel."},
        {"Reassign the workforce to specialize. Terraces and residences add room. Changing projects discards work. Iron and rare earths last 42 productive turns.",
        "Every six supply costs one credit per turn. Tanks use three, guns two, other soldiers one. Running a deficit with no cash shrinks armies.",
        "High taxes, crowding and disasters lower loyalty. Low loyalty cuts output. Hold festivals or build residences to prevent revolts. Repair damaged cities or wait."},
        {"D opens Relations. Offer trade, then peace. Combining them earns favor each round. Send aid to improve opinion. Human rivals accept offers on their own turn.",
        "Use P for taxes, government and beliefs. A republic creates culture. Build a sanctuary, then right-click a nearby rival tile to convert it over several orders.",
        "Computing opens espionage. Send a spy to reveal a rival and steal research. Sabotage delays their capital. An embargo closes trade. Peace blocks hostile orders."},
        {"Move troops to your frontier with a right-click on friendly territory. Rally draws reserves from neighboring land. March up to four connected hexes, or seven with Engines.",
        "Right-click an adjacent defender to review odds before committing. Hills, forests, walls, veterans and technology matter. A paid general improves your chances.",
        "Take command to play four minutes in 3D. Secure posts or destroy the HQ. Combat is against an AI garrison. A completed result changes the campaign. Withdrawal cancels the sortie."},
        {"Conquer rival cities, accumulate wealth, discover stellar physics, build cultural influence, earn diplomatic favor or complete a colony ship. Press V for exact targets.",
        "Guilds and power grids speed construction. Use Rocketry for a station, then Fusion for a lunar base. The colony ship needs 40 ore at the start.",
        "Partners share vision and victory. Highest legacy score at round 120 breaks a long stalemate. Population, territory, armies, science, culture, wealth, space and favor count."},
        {"In a city press T to train workers or soldiers. Press N to visit new groups. U lists every type. Tab cycles mobile groups. W finds the next worker.",
        "Select the worker and right-click a friendly hex outside a city. A farm feeds adjacent cities. A sawmill boosts nearby production. A mine adds ore. Roads add credits and range.",
        "Rangers beat infantry, especially in rough ground. Scouts hunt rangers and guns. Tanks win in the open. Artillery breaks cities and hits tanks but needs protection."},
        {"Double-click or press Z to see a tile up close. Hover over workers, troops, cities or resource markers for details. Scroll in and out around the pointer.",
        "Click a figure or its count to command that type. Keys 1 to 6 select types in sidebar order. 0 selects the army. Right-click a highlighted tile to move or attack.",
        "Your guard stays behind. Green marks friendly moves, gold claims, red possible attacks. M fits the whole world. Click known land to return there."}
    };
    for(int i=0;i<8;++i)button({228,225+68.f*i,291,54},headers[i],[=]{guide=i;},guide==i?2:0);
    text(568,266,633,headers[guide],27,gold,2);
    for(int i=0;i<3;++i){
        float y=321+i*112.f;
        text(568,y+11,44,"0"+num(i+1),16,mint,3);
        text(610,y,585,lines[guide][i],18,paper,0,0,107);
    }
    button({568,701,221,48},guide==7?"Return":"Next chapter",[&]{if(guide==7)panel=None;else ++guide;},1);
    text(840,725,363,"F5   Archive      /      F9   Restore",15,muted,3,2);
}
void Client::fightPanel(){
    auto f=forecast(w,selection,target,detachment);auto& t=w.tiles[target];
    text(230,243,926,(t.pop?cityName(t):string(terrainNames[t.terrain])+" "+num(target+1))+"    /    "+(t.owner<0?string("Independent"):nations[t.owner]),23,paper,2);
    text(230,305,451,"Your strength    "+num(f.attack),20,mint,1);
    text(729,305,478,"Defender    "+num(f.defense),20,red,1,2);
    meter(230,342,976,f.attack,f.attack+f.defense);
    text(230,382,974,num(deployable(w.tiles[selection],detachment))+" "+(detachment<0?"troops":unitNames[detachment])+" attacking   /   "+num(t.army)+" defending   /   Includes terrain, counters, rank and defenses.",17,muted);
    action({230,426,306,58},"Auto-resolve    "+num(f.odds)+"%",Assault,selection,target);
    action({565,426,306,58},"General    "+num(min(98,f.odds+12))+"%   /   12 cr",Delegate,selection,target);
    string why=check(w,Assault,selection,target,detachment);
    button({900,426,306,58},"Take command    3D",why.empty()?Fn([&]{commandBattle();}):Fn{},why.empty()?1:0,why,18);
    text(230,511,306,"Resolve immediately. The percentage is your chance of victory.",17,muted,0,0,130);
    text(565,511,306,"Delegate to a general for better odds and fewer losses.",17,muted,0,0,130);
    text(900,511,306,"Play a four-minute battle against an AI defender. Capture posts or destroy its HQ.",17,muted,0,0,144);
    line(230,661,1206,661);
    action({230,697,310,51},"Convert    10 culture",Convert,selection,target);
    text(568,701,628,"A sanctuary can sway a border from up to three hexes away. Repeated influence can bring it into your nation.",16,muted,0,0,67);
}
void Client::gameOver(){
    int s=w.winner;drawAtlas(rt,fonts.Get(),w,{66,89,39},-1,-1,-1,time);
    box({0,0,1440,900},bg,.75f);box({255,112,930,684},bg);border({255,112,930,684},gold);
    motif(720,196,43,colors[s]);
    bool win=w.human(s)||(w.teams&&w.human(s^1));
    text(310,282,820,w.humans>1?"C A M P A I G N    C O M P L E T E":win?"V I C T O R Y":"D E F E A T",18,gold,1,1);
    text(294,345,852,string(nations[s])+(w.teams?string(" and ")+nations[s^1]:"")+(w.teams?" prevail":" prevails"),40,paper,2,1);
    text(295,408,850,string(wins[w.ending])+" victory    /    Round "+num(w.round)+"    /    Seed "+num(w.seed),20,mint,1,1);
    for(int i=0;i<w.players;++i){
        float y=483.f+i*43;line(327,y-22,1111,y-22);
        text(337,y,219,nations[i],18,colors[i],1);text(572,y,180,cities(towns(w,i)),17,paper);
        text(760,y,189,num(land(w,i))+" hexes",17,muted);text(936,y,161,num(score(w,i))+" legacy",17,paper,1,2);
    }
    button({543,699,354,53},"Return to title",[&]{page=Home;panel=None;preview();},1);
}
void Client::show(Panel p){
    if((p==Industry||p==Train)&&(selection<0||w.tiles[selection].owner!=w.active||!w.tiles[selection].pop)){toast("Select one of your cities to produce.");return;}
    if(p==Foreign&&(rival>=w.players||rival==w.active))rival=(w.active+1)%w.players;
    if(p==Guide)guide=0;
    if(p==Roster)rosterPage=0;
    if(p==Cities)cityPage=0;
    panel=p;
}
void Client::saveTurn(){
    if(save(w,autosave()))haveSave=true;
    else toast("Autosave failed. Use F5 to retry a manual archive.");
}
void Client::enter(){
    transit={};hidden=overview=false;panel=None;message.clear();newest=-1;wheelTarget=0;
    if(w.winner>=0){page=Finished;return;}
    page=Map;cam.r=95;focus(capital(w,w.active));
}
void Client::open(bool archive){
    if(!load(w,readPath(archive))){toast("Cannot load this save. Try another archive.");return;}
    panel=None;
    if(w.humans>1&&w.winner<0)page=Pass;
    else enter();
}
void Client::endTurn(){
    transit={};int before=w.active;panel=None;message.clear();newest=-1;
    do{
        advance(w);
        if(w.winner>=0||w.human(w.active))break;
        computer(w);
    }while(w.winner<0);
    saveTurn();
    if(w.winner<0&&w.humans>1&&before!=w.active)page=Pass;
    else if(w.winner<0&&w.tiles[selection].owner==w.active){
        target=-1;
        if(detachment>=0&&!troops(w.tiles[selection],detachment))detachment=-1;
    }else enter();
}
void Client::order(Action a,int i,int j){
    bool movement=a==March||a==MoveWorker||a==AdvanceLine||a==Claim;
    Tile stationed{};int range=movement?moveRange(w,i,detachment):0;
    if(movement&&w.inside(j))stationed=w.tiles[j];
    string error=act(w,a,i,j,detachment);
    if(!error.empty()){toast(error);return;}
    transit={};
    if(movement){
        transit.stationed=stationed;
        transit.path=marchPath(w,i,j,range);
        if(transit.path.empty())transit.path={i,j}; // port crossing
        transit.began=GetTickCount64();
        auto& q=w.tiles[j];auto& m=transit.moving;
        m.owner=w.active;m.army=q.army-stationed.army;m.workers=q.workers-stationed.workers;
        for(int k=Scout;k<=Gun;++k)m.specialists[k-1]=troops(q,k)-troops(stationed,k);
    }
    if(a==Workforce||a==Build||a==Research||a==Assault||a==Delegate||a==Convert)panel=None;
    if(a==Claim||a==AdvanceLine||a==March||a==MoveWorker||((a==Assault||a==Delegate||a==Convert)&&w.tiles[j].owner==w.active)){
        selection=j;
        if(w.tiles[j].pop)toast(cityName(w.tiles[j])+" selected.");
    }
    if(a==Claim||a==AdvanceLine)toast("Land claimed. One guard stayed behind.");
    if(a==MoveWorker)toast("Worker moved. Choose a project here or right-click another friendly tile.");
    if(a==Improve||a==Rush)toast(w.log[w.active].front());
    if((a==Muster||a==Rush)&&w.tiles[i].ready>=0)detachment=w.tiles[i].ready;
    if(a==Build&&trainedKind(j)>=0)toast(cityName(w.tiles[i])+" is training "+string(projects[j].name)+".");
    if(detachment>=0&&!troops(w.tiles[selection],detachment))detachment=-1;
    if(a==March)toast("Troops moved. Right-click adjacent land to expand or attack.");
    if(a==Assault||a==Delegate||a==Settle)toast(w.log[w.active].front());
    if(a==Convert&&w.tiles[j].owner!=w.active)toast("Border influence    "+num(w.tiles[j].influence)+" / "+num(50+(w.tiles[j].pop?w.tiles[j].loyalty:0)));
    if(w.winner>=0){enter();saveTurn();}
}
void Client::engage(int j){
    if(selection<0||j<0||j==selection)return;
    auto& t=w.tiles[j];
    if(w.tiles[selection].owner!=w.active){toast("Select your garrison first.");return;}
    if(!visible(w,w.active,j)){toast("You need sight of this hex. Scout or survey closer land.");return;}
    if(detachment==Worker)order(MoveWorker,selection,j);
    else if(t.owner==w.active)order(March,selection,j);
    else if(t.owner<0&&!t.army)order((GetKeyState(VK_SHIFT)&0x8000)?Claim:AdvanceLine,selection,j);
    else{
        auto reason=check(w,Assault,selection,j,detachment);
        if(!reason.empty()&&!check(w,Convert,selection,j).empty()){toast(reason);return;}
        target=j;show(Conflict);
    }
}
void Client::click(Pt p,bool right){
    transit={};
    if(!right)for(auto it=hits.rbegin();it!=hits.rend();++it)if(it->rect.has(p)){
        auto fn=it->fn;if(fn)fn();else if(!it->tip.empty())toast(it->tip);
        return;
    }
    if(panel!=None||page!=Map||p.y<80||p.y>817||(!hidden&&p.x>=1098))return;
    int j=pick(cam,p.x,p.y);if(!w.inside(j))return;
    if(right){engage(j);return;}
    if(!(w.tiles[j].seen&(1<<w.active))){toast("Uncharted land. Expand or use Survey.");return;}
    selection=j;target=-1;detachment=-1;
    if(overview||cam.r<=44)focus(j);
    else if(w.tiles[j].owner==w.active)detachment=pickFigure(w.tiles[j],cam,j,p.x,p.y);
}
void Client::key(int k){
    transit={};
    if(panel!=None){
        if(k==VK_ESCAPE)panel=None;
        else if(k=='T'&&panel==Industry)show(Train);
        else if(k=='B'&&panel==Train)show(Industry);
        return;
    }
    if(page==Pass){if(k==VK_RETURN)enter();return;}
    if(page==Home){if(k==VK_RETURN){if(haveSave)open(false);else page=Setup;}return;}
    if(page==Setup){
        if(k==VK_ESCAPE)page=Home;
        if(k==VK_RETURN){if(haveSave)show(Overwrite);else{preview();enter();saveTurn();}}
        return;
    }
    if(page==Finished){if(k==VK_ESCAPE||k==VK_RETURN){page=Home;preview();}return;}
    switch(k){
    case VK_RETURN:endTurn();break;
    case VK_ESCAPE:show(Pause);break;
    case 'C':show(Cities);break;
    case 'U':show(Roster);break;
    case 'T':show(Train);break;
    case 'W':nextUnit(Worker);break;
    case 'N':arrival();break;
    case VK_TAB:nextUnit(-1);break;
    case '0':case '1':case '2':case '3':case '4':case '5':case '6':selectKind(k-'1');break;
    case 'R':show(Study);break;
    case 'B':show(Industry);break;
    case 'P':show(Domestic);break;
    case 'D':show(Foreign);break;
    case 'V':show(Goals);break;
    case 'J':show(Archives);break;
    case VK_F1:case VK_OEM_2:show(Guide);break;
    case VK_SPACE:hidden=!hidden;adjust();break;
    case 'H':focus(capital(w,w.active));break;
    case 'M':mapToggle();break;
    case 'Z':detail();break;
    case VK_F5:toast(save(w,manual())?"Campaign archived.":"Archive failed.");break;
    case VK_F9:open(true);break;
    case VK_LEFT:cam.x+=80;adjust();break;
    case VK_RIGHT:cam.x-=80;adjust();break;
    case VK_UP:cam.y+=80;adjust();break;
    case VK_DOWN:cam.y-=80;adjust();break;
    }
}
}
namespace empire {
void Client::commandBattle(bool skip){
    if(panel!=Conflict||!check(w,Assault,selection,target,detachment).empty())return;
    auto path=root/L"Theater.exe";auto f=forecast(w,selection,target,detachment);
    auto dir=folder/(L"sortie-"+std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount64()));
    if(!fs::is_regular_file(path)){toast("Keep Theater.exe beside Empires.exe to use field command.");return;}
    std::error_code ec;
    if(!fs::create_directory(dir,ec)){toast("Cannot prepare orders. Check save permissions.");return;}
    auto mission=dir/L"mission.txt",outcome=dir/L"outcome.txt";
    std::ofstream stream(mission);
    stream<<"1 "<<(1+(w.rng%999999))<<" "<<w.tiles[target].terrain<<" "<<f.attack<<" "<<f.defense<<" "<<w.civ[w.active].era<<"\n";
    stream.close();
    auto clean=[&]{fs::remove(mission,ec);fs::remove(outcome,ec);fs::remove(dir,ec);};
    std::wstring args=L"\""+path.wstring()+L"\" ";
    if(testing)args+=skip?L"--abort ":L"--verify ";
    args+=L"\""+dir.wstring()+L"\"";
    STARTUPINFOW startInfo{};startInfo.cb=sizeof(startInfo);PROCESS_INFORMATION proc{};
    if(!stream.good()||!CreateProcessW(path.c_str(),args.data(),nullptr,nullptr,FALSE,0,nullptr,dir.c_str(),&startInfo,&proc)){
        clean();toast("Cannot start field command. Campaign unchanged.");return;
    }
    CloseHandle(proc.hThread);
    if(!testing)ShowWindow(hwnd,SW_HIDE);
    while(MsgWaitForMultipleObjects(1,&proc.hProcess,FALSE,INFINITE,QS_ALLINPUT)==WAIT_OBJECT_0+1){
        MSG m{};while(PeekMessage(&m,nullptr,0,0,PM_REMOVE)){
            if(m.message==WM_PAINT||m.message==WM_SIZE||m.message==WM_DISPLAYCHANGE)DispatchMessage(&m);
        }
    }
    DWORD code=1;GetExitCodeProcess(proc.hProcess,&code);CloseHandle(proc.hProcess);
    if(!testing){ShowWindow(hwnd,SW_SHOW);SetForegroundWindow(hwnd);}
    int v=0,win=0,survived=0,loss=0;string extra;
    std::ifstream input(outcome);
    bool valid=code==0&&(input>>v>>win>>survived>>loss)&&v==1&&(win==0||win==1)&&survived>=0&&survived<=100&&loss>=0&&loss<=100&&!(input>>extra);
    input.close();clean();
    if(!valid){toast(code==2?"Withdrew. Your army is unchanged.":"Field result unavailable. Your army is unchanged.");return;}
    battleResult(w,f,win!=0,survived,loss);
    panel=None;if(win)selection=target;
    if(detachment>=0&&!troops(w.tiles[selection],detachment))detachment=-1;
    toast(w.log[w.active].front());saveTurn();if(w.winner>=0)enter();
}
void Client::photo(const wchar_t* name){
    ComPtr<IWICImagingFactory> f;ComPtr<IWICBitmap> bmp;
    ok(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&f)));
    ok(f->CreateBitmap(1440,900,GUID_WICPixelFormat32bppPBGRA,WICBitmapCacheOnLoad,&bmp));
    ComPtr<ID2D1RenderTarget> surface;
    ok(factory->CreateWicBitmapRenderTarget(bmp.Get(),D2D1::RenderTargetProperties(),&surface));
    rt=surface.Get();rt->BeginDraw();rt->Clear(D2D1::ColorF(bg));paint();ok(rt->EndDraw());
    ComPtr<IWICStream> io;ComPtr<IWICBitmapEncoder> enc;ComPtr<IWICBitmapFrameEncode> frame;
    ok(f->CreateStream(&io));ok(io->InitializeFromFilename((folder/name).c_str(),GENERIC_WRITE));
    ok(f->CreateEncoder(GUID_ContainerFormatPng,nullptr,&enc));ok(enc->Initialize(io.Get(),WICBitmapEncoderNoCache));
    ok(enc->CreateNewFrame(&frame,nullptr));ok(frame->Initialize(nullptr));ok(frame->WriteSource(bmp.Get(),nullptr));ok(frame->Commit());ok(enc->Commit());
    brush.Reset();rt=nullptr;
}
int Client::verify(){
    auto expect=[&](bool b,const char* title){
        report<<(b?"PASS ":"FAIL ")<<title<<std::endl;
        if(!b)throw std::runtime_error(title);
    };
    haveSave=false;render();expect(window!=nullptr,"Direct2D window rendering");photo(L"title.png");
    click({266,528});expect(page==Setup,"New campaign from Home");
    photo(L"setup.png");click({369,649});expect(w.first==3&&w.human(3),"Player nation selection");
    click({110,600});click({1070,786});expect(page==Map&&selection==w.home(0),"Capital focus");
    photo(L"map.png");click({1310,590});expect(panel==Industry,"Production controls");photo(L"production.png");click({976,731});expect(w.tiles[selection].governor,"Governor enabled");
    click({350,287});
    expect(w.tiles[selection].project==Farm&&panel==None,"Assign terraces");
    render();click({1233,735});expect(panel==Labor,"Workforce controls");
    photo(L"workforce.png");click({319,475});expect(w.tiles[selection].jobs==2&&w.ap==3,"Assign engineers");
    key('R');photo(L"study.png");click({286,347});expect(w.civ[0].research==Writing,"Redirect science");
    key('D');photo(L"relations.png");key(VK_ESCAPE);
    key('V');photo(L"victories.png");key(VK_ESCAPE);
    key('P');photo(L"policy.png");key(VK_ESCAPE);
    key(VK_F1);photo(L"guide.png");key(VK_ESCAPE);
    int startTile=selection;
    int src=-1,dst=-1;
    for(int a:nearTiles(startTile))for(int b:nearTiles(a))if(w.tiles[b].owner<0&&w.tiles[b].terrain!=6){src=a;dst=b;}
    expect(src>=0,"Frontier exists");
    click(center(cam,src),true);click(center(cam,dst),true);
    expect(w.tiles[dst].owner==0&&w.ap==1,"Right-click march and claim");
    key('M');expect(overview,"Atlas overview");key('M');
    key(VK_F5);key(VK_RETURN);expect(w.round==2&&w.active==0,"AI handoff");
    key(VK_F9);expect(w.round==1&&w.tiles[dst].owner==0,"Archive restore");
    message.clear();start(w,9541,1,4,2,true,1);enter();key(VK_RETURN);
    expect(page==Pass&&w.active==1,"Private hotseat handoff");key(VK_RETURN);
    expect(page==Map&&selection==starts[1],"Ally capital focus");
    key(VK_RETURN);expect(w.round==2&&w.active==0,"Two computer opponents respond");
    key(VK_RETURN);
    int a=selection,b=nearTiles(a).front();w.tiles[b].owner=2;w.tiles[b].army=7;
    engage(b);expect(panel==Conflict,"Tactical choices");photo(L"council.png");
    int ap=w.ap;
    commandBattle(true);
    expect(panel==Conflict&&w.ap==ap&&message.find("Withdrew")!=string::npos,"Withdraw without loss");
    commandBattle();
    expect(panel==None&&w.ap==ap-1,"3D battle result committed");
    World saved;expect(load(saved,autosave())&&saved.tiles[b].army==w.tiles[b].army&&saved.ap==w.ap,"Tactical result persisted");
    start(w,51703,0,4,1,false,1,2);enter();
    int home=w.home(0);
    expect(w.cols==47&&w.rows==31&&w.tiles[home].workers==1,"Vast founding worker");
    key('T');photo(L"train.png");click({391,331});
    expect(panel==None&&w.tiles[home].project==Workers,"Train a worker");
    for(int q=0;q<8&&w.tiles[home].project;++q)endTurn();
    key('N');expect(detachment==Worker&&selection==home&&w.tiles[home].workers==2,"Find new workers after AI handoff");
    key('U');photo(L"roster.png");key(VK_ESCAPE);
    key('Z');photo(L"close.png");
    auto pickKind=[&](int kind){
        auto origin=center(cam,selection);
        for(int x=-205;x<205;++x)for(int y=5;y<145;y+=3){
            Pt pt={origin.x+x,origin.y+y};
            if(pickFigure(w.tiles[selection],cam,selection,pt.x,pt.y)==kind){
                click(pt);return selection==home&&detachment==kind;
            }
        }
        return false;
    };
    expect(pickKind(Ranger)&&pickKind(Worker),"Close-up ranger and worker hit tests");
    key('Z');render();click(center(cam,home+1),true);
    expect(selection==home+1&&w.tiles[home].workers==1&&w.tiles[home+1].workers==1,"Send a worker to grain");
    expect(transit.path.size()==2&&transit.moving.workers==1&&transit.moving.army==0,"Worker follows connected route");
    transit.began-=140;photo(L"march.png");
    render();click({1175,482});expect(w.tiles[home+1].improvement==Crops,"Farm through inspector");
    message.clear();key('Z');photo(L"farm.png");key('Z');
    key('H');key('2');click(center(cam,home+1),true);
    expect(selection==home+1&&troops(w.tiles[home+1],Scout)==2&&w.tiles[home].army==8,"March only scouts");
    key('M');photo(L"vast.png");
    auto corner=center(cam,(w.rows-1)*Cols+w.cols-1);
    expect(cam.r<14&&corner.x<1098&&corner.y<817&&cam.x>=0&&cam.y>=80,"Fit the whole Vast map");
    click(center(cam,home));expect(!overview&&selection==home,"Jump to location from atlas");
    Pt anchor=center(cam,home+1);wheel(6.f,anchor);
    for(int z=0;z<20;++z)tickZoom();
    auto here=center(cam,home+1);
    expect(std::abs(cam.r-380)<.01f&&std::hypot(here.x-anchor.x,here.y-anchor.y)<.05f,"Deep cursor-anchored zoom");
    wheel(.001f,anchor);for(int z=0;z<20;++z)tickZoom();
    expect(overview&&cam.r==fit(),"Wheel returns to whole map");
    w.civ[0].tech|=(1<<Steel)|(1<<Engines);w.civ[0].money=500;
    w.ap=4;key('H');order(Rally,home,0);
    for(int k:{Guns,Tanks}){order(Build,home,k);order(Rush,home,0);}
    message.clear();key('Z');photo(L"all-units.png");
    expect(pickKind(Gun)&&pickKind(Tank),"Artillery and tanks selectable after training");
    key(VK_F5);key(VK_F9);key('N');
    expect(w.cols==47&&detachment==Tank&&w.tiles[home+1].improvement==Crops,"Vast reload restores units, arrivals and worker projects");
    key('M');for(auto& t:w.tiles)t.seen|=17;
    mouse={-100,-100};photo(L"world.png");
    start(w,15483,2,4,1,false,1);enter();
    for(int i=0;i<Limit&&page==Map;++i){computer(w);if(w.winner>=0){enter();break;}endTurn();}
    expect(page==Finished&&w.winner>=0,"Campaign reaches end screen");photo(L"finish.png");
    key(VK_RETURN);expect(page==Home,"Returned to title");
    report<<"Empires 1.1.0 verification complete"<<std::endl;return 0;
}
static LRESULT CALLBACK process(HWND hwnd,UINT msg,WPARAM key,LPARAM data){
    auto* app=reinterpret_cast<Client*>(GetWindowLongPtr(hwnd,GWLP_USERDATA));
    if(!app)return DefWindowProc(hwnd,msg,key,data);
    auto& a=*app;
    auto point=[&](long x,long y)->Pt{return {(x-a.dx)/a.scale,(y-a.dy)/a.scale};};
    auto move=[&]{a.mouse=point(GET_X_LPARAM(data),GET_Y_LPARAM(data));};
    switch(msg){
    case WM_CLOSE:
        if((a.page==Map||a.page==Pass)&&!save(a.w,a.autosave())&&
           MessageBoxW(hwnd,L"Save failed. Leave without saving?",L"Abner Empires",MB_YESNO|MB_ICONWARNING)!=IDYES)return 0;
        DestroyWindow(hwnd);return 0;
    case WM_DESTROY:PostQuitMessage(0);return 0;
    case WM_ERASEBKGND:return 1;
    case WM_SIZE:if(key!=SIZE_MINIMIZED)a.size();return 0;
    case WM_PAINT:{
        PAINTSTRUCT p;BeginPaint(hwnd,&p);if(!IsIconic(hwnd))a.render();EndPaint(hwnd,&p);return 0;
    }
    case WM_GETMINMAXINFO:reinterpret_cast<MINMAXINFO*>(data)->ptMinTrackSize={952,635};return 0;
    case WM_TIMER:a.tickZoom();if(!IsIconic(hwnd))InvalidateRect(hwnd,nullptr,FALSE);return 0;
    case WM_KEYDOWN:if(!(data&(1<<30))||key==VK_LEFT||key==VK_RIGHT||key==VK_UP||key==VK_DOWN)a.key(int(key));break;
    case WM_LBUTTONDBLCLK:{
        move();
        if(a.page==Map&&a.panel==None&&a.mouse.y>=80&&a.mouse.y<817&&a.mouse.x<(a.hidden?1440:1098)
           &&pick(a.cam,a.mouse.x,a.mouse.y)==a.selection)a.detail();
        break;
    }
    case WM_LBUTTONDOWN:case WM_RBUTTONDOWN:case WM_MBUTTONDOWN:
        move();a.wheelTarget=0;a.down=a.last=a.mouse;a.drag=msg==WM_LBUTTONDOWN?1:msg==WM_RBUTTONDOWN?2:3;a.moved=false;SetCapture(hwnd);break;
    case WM_MOUSEMOVE:
        move();
        if(a.drag&&a.page==Map&&a.panel==None){
            if(std::hypot(a.mouse.x-a.down.x,a.mouse.y-a.down.y)>5)a.moved=true;
            if(a.moved){a.cam.x+=a.mouse.x-a.last.x;a.cam.y+=a.mouse.y-a.last.y;a.adjust();}
            a.last=a.mouse;
        }break;
    case WM_CAPTURECHANGED:a.drag=0;return 0;
    case WM_LBUTTONUP:case WM_RBUTTONUP:case WM_MBUTTONUP:{
        move();int old=a.drag;a.drag=0;ReleaseCapture();
        if(old&&!a.moved&&old!=3){a.render();a.click(a.mouse,old==2);}
        break;
    }
    case WM_MOUSEWHEEL:if(a.page==Map&&a.panel==None){
        POINT p{GET_X_LPARAM(data),GET_Y_LPARAM(data)};ScreenToClient(hwnd,&p);
        a.wheel(powf(1.22f,GET_WHEEL_DELTA_WPARAM(key)/120.f),point(p.x,p.y));
    }break;
    default:return DefWindowProc(hwnd,msg,key,data);
    }
    InvalidateRect(hwnd,nullptr,FALSE);return 0;
}
} // namespace empire
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR,int show){
    int count=0;LPWSTR* args=CommandLineToArgvW(GetCommandLineW(),&count);
    bool test=args&&count==2&&std::wstring(args[1])==L"--verify";
    if(args)LocalFree(args);
    SetProcessDPIAware();HRESULT initialized=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
    int code=1;
    try{
        empire::Client a;a.testing=test;
        WNDCLASSW wc{};wc.style=CS_DBLCLKS;wc.hInstance=instance;wc.lpfnWndProc=empire::process;wc.lpszClassName=L"AbnerEmpires";
        wc.hIcon=LoadIcon(instance,MAKEINTRESOURCE(1));wc.hCursor=LoadCursor(nullptr,IDC_ARROW);
        RegisterClass(&wc);
        RECT work{};SystemParametersInfo(SPI_GETWORKAREA,0,&work,0);
        int width=std::min(1456L,work.right-work.left),height=std::min(940L,work.bottom-work.top);
        a.hwnd=CreateWindow(wc.lpszClassName,L"Abner Empires   /   1.1.0",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,width,height,nullptr,nullptr,instance,nullptr);
        if(!a.hwnd)throw std::runtime_error("Unable to create the main window.");
        a.init();SetWindowLongPtr(a.hwnd,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(&a));a.size();
        if(test)code=a.verify();
        else{
            ShowWindow(a.hwnd,show);SetTimer(a.hwnd,1,40,nullptr);MSG m{};
            while(GetMessage(&m,nullptr,0,0)>0){TranslateMessage(&m);DispatchMessage(&m);}
            code=0;
        }
    }catch(const std::exception& ex){
        if(test)std::ofstream("empires-error.txt")<<ex.what();
        else MessageBoxA(nullptr,ex.what(),"Abner Empires",MB_OK|MB_ICONERROR);
    }
    if(SUCCEEDED(initialized))CoUninitialize();
    return code;
}
