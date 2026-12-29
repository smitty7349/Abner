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
#include <random>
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
enum Panel { None, Guide, Industry, Study, Foreign, Domestic, Goals, Archives, Conflict, Pause, Cities, Labor, Overwrite, Train, Roster, ReviewMoves, Works, Incoming, Promotions, Standings, Operations };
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
    int drag=0;bool gathering=false,moved=false,testing=false,hidden=false,overview=false,haveSave=false;
    World w;
    int selection=-1,target=-1,rival=1,guide=0,climate=0,players=4,humans=1,skill=1;
    std::array<int,Players> greeted{};
    int worksPage=0,journalPage=0,aim=-1;
    int replaceSite=-1,replaceProject=NoWork;
    void duneButton(Rect area,int site,int item);
    // The original number keys must still reach workers and settlers.
    static constexpr int shortcut(int k){return k=='6'?Worker:k=='7'?Settler:k-'1';}
    int rosterTypes=0,reviewTypes=0,groupPage=0;
    int trainingPage=0,opsPage=0,opsTab=0;
    bool availableBuildingsOnly=false;
    std::array<unsigned char,N> trainingFilter{};
    std::vector<int> trainingChoices()const;
    std::vector<int> operationsChoices()const;
    bool productionKey(int);
    void flipProduction(int);
    void switchOperations(int);
    bool selectCarrier()const{
        return w.inside(selection)&&w.tiles[selection].ship==w.active&&w.tiles[selection].vessel==Carrier;
    }
    void operations();
    void standings();
    void nextShip();
    void nextAirbase();
    void navalOrders(int);
    void aimOverlay(int);
    void beginAim(int);
    void fireAt(int);
    void cityOverview();
    int guardReady(bool commit);
    bool redirect=false,confirmWar=false;
    std::vector<WorkerPlan> worksForecast;
    Threat threat{};
    int outgoing=-1;
    string defenseResult;
    int yieldTo=-1;
    void yieldFields();
    int mapSize=1,detachment=-1,rosterPage=0,cityPage=0;
    bool teams=false,opposing=false;
    Page page=Home;Panel panel=None;
    string message;ULONGLONG expires=0;
    bool greeting=false;
    std::ofstream report;
    void toast(string text){greeting=false;message=std::move(text);expires=GetTickCount64()+2100;}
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
        titleScene();
    }
    std::wstring autosave()const{return (folder/L"campaign-v14.sav").wstring();}
    std::wstring manual()const{return (folder/L"archive-v14.sav").wstring();}
    std::wstring readPath(bool archive)const{
        auto path=archive?manual():autosave();
        if(!fs::exists(path))path=(folder/(archive?L"archive-v13.sav":L"campaign-v13.sav")).wstring();
        if(!fs::exists(path))path=(folder/(archive?L"archive-v12.sav":L"campaign-v12.sav")).wstring();
        if(!fs::exists(path))path=(folder/(archive?L"archive-v11.sav":L"campaign-v11.sav")).wstring();
        if(!fs::exists(path))path=(folder/(archive?L"archive-v10.sav":L"campaign-v10.sav")).wstring();
        if(!fs::exists(path))path=(folder/(archive?L"archive-v9.sav":L"campaign-v9.sav")).wstring();
        if(!fs::exists(path))path=(folder/(archive?L"archive-v8.sav":L"campaign-v8.sav")).wstring();
        if(!fs::exists(path))path=(folder/(archive?L"archive-v7.sav":L"campaign-v7.sav")).wstring();
        if(!fs::exists(path))path=(folder/(archive?L"archive-v6.sav":L"campaign-v6.sav")).wstring();
        if(!fs::exists(path))path=(folder/(archive?L"archive-v5.sav":L"campaign-v5.sav")).wstring();
        if(!fs::exists(path))path=(folder/(archive?L"archive-v4.sav":L"campaign-v4.sav")).wstring();
        if(!fs::exists(path))path=(folder/(archive?L"archive-v3.sav":L"campaign-v3.sav")).wstring();
        if(!fs::exists(path))path=(folder/(archive?L"archive-v2.sav":L"campaign-v2.sav")).wstring();
        return fs::exists(path)?path:(folder/(archive?L"archive.sav":L"campaign.sav")).wstring();
    }
    // Title scenery is independent of the next campaign.
    void titleScene(){start(w,51703,0,4,1,false,1,1);}
    void beginCampaign(){
        std::mt19937 rng(testing?51703u:std::random_device{}());
        const int seed=testing?51703:std::uniform_int_distribution<int>(1,9999999)(rng);
        int first=testing?0:std::uniform_int_distribution<int>(0,players-1)(rng);
        if(teams&&humans==2)first=(first&~1)+int(opposing);
        start(w,seed,climate,players,humans,teams,skill,mapSize,true);
        w.active=w.first=first;
        greeted={};
        enter();saveTurn();
    }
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
    void text(float x,float y,float width,const string& s,int sz=17,Color c=paper,int style=0,int align=0,float height=0,float alpha=1){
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
        rt->DrawText(u,n,format.Get(),{x,y,x+width,y+height},pen(c,alpha),D2D1_DRAW_TEXT_OPTIONS_CLIP);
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
        auto why=check(w,a,i,j,a==Improve?-1:detachment);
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
    Action attackOrder=Assault;
    string routeHint;
    Action mapAction(int to,bool shift,bool ctrl)const;
    int marchStop(int to,const Routes& reach,bool paving)const;
    void mapOrders(int hovered);
    void beginGather();
    Gathering gatherArea(bool commit);
    void drawGather(const Gathering& group);
    void gatherPanel(const Gathering& group);
    void finishGather();
    float worldWidth()const{return (w.cols+.5f)*1.732051f;}
    float worldHeight()const{return (w.rows-1)*1.5f+2;}
    float fit()const{return min((hidden?1410.f:1068.f)/worldWidth(),640.f/worldHeight());}
    void popup();
    void tutorial();
    void policies();
    int removeSlot=-1;
    void queuePanel();
    void addProject(int project);
    void projectsPanel();
    void studies();
    void relations();
    void milestones();
    void fightPanel();
    void gameOver();
    void replaySetup();
    void focus(int i);
    void adjust();
    void zoom(float factor,Pt p);
    void mapToggle();
    void detail();
    void order(Action a,int i,int j);
    void engage(int j,bool shift=false,bool ctrl=false);
    void saveTurn();
    void open(bool archive);
    void endTurn();
    int remainingMoves()const;
    void toggleHold();
    void toggleFortify();
    void autoExplore();
    void cityWorks();
    void veteranPanel();
    void toggleAuto(bool local=false);
    void doSpecial();
    void runOpponents(bool resume);
    void defend(bool boost);
    void incoming();
    void requestEnd(bool alwaysReview=false);
    void reviewMoves();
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
    if(page==Map&&w.uncharted&&panel==None&&w.human(w.active)&&!gathering){
        int s=w.active,fresh=w.contacts[s]&~greeted[s];
        if(fresh){
            string names;
            for(int i=0;i<w.players;++i)if(fresh&(1<<i)){
                if(names.empty())rival=i;
                else names+=", ";
                names+=nations[i];
            }
            greeted[s]|=fresh;
            toast("First contact    /    "+names+"        Press D for relations");
            greeting=true;expires=GetTickCount64()+4800;
        }
    }
    if(page==Home||page==Setup)mainMenu();
    else if(page==Pass){
        int s=w.active;
        box({0,0,1440,900},bg);
        motif(720,272,57,gold);
        text(0,380,1440,"P A S S    T H E    C O M M A N D",17,gold,1,1);
        text(0,450,1440,"Player "+num(w.seat(s)+1),52,paper,2,1);
        text(0,512,1440,"Round "+num(w.round)+(w.teams?"    /    Allied command":""),19,muted,0,1);
        button({548,590,344,60},"Reveal map      Enter",[&]{enter();},1);
    }else if(page==Finished)gameOver();
    else if(panel!=Incoming)board();
    if(panel!=None)popup();
    const auto now=GetTickCount64();
    if((!greeting||panel==None)&&panel!=ReviewMoves&&panel!=Incoming&&!gathering&&now<expires&&!message.empty()){
        float opacity=min(1.f,float(expires-now)/510.f);
        float top=panel!=None||page!=Map?824.f:aim>=0?677.f:735.f;
        if(panel==None&&page==Map&&mouse.y>top-20&&mouse.y<top+72)opacity*=.15f;
        const bool compact=greeting&&panel==None&&page==Map&&!hidden;
        float x=compact?282.f:panel==None&&page==Map&&!hidden?176.f:282.f,width=compact?582.f:876.f;
        box({x,top,width,58},bg,.94f*opacity);
        box({x,top,4,58},gold,opacity);
        text(x+14,top+8,width-28,message,16,gold,1,1,46,opacity);
    }
    for(auto it=hits.rbegin();it!=hits.rend();++it)if(it->rect.has(mouse)){
        if(!it->tip.empty()&&!drag){
            float height=it->tip.size()>130?121.f:it->tip.size()>85?98.f:70.f;
            float x=clamp(mouse.x-181,10.f,1040.f),y=mouse.y>height+22?mouse.y-height-17:mouse.y+25;
            box({x,y,387,height},ink);border({x,y,387,height},ed);
            text(x+14,y+8,359,it->tip,15,paper,0,0,height-14);
        }break;
    }
    rt->PopAxisAlignedClip();
}
void Client::mainMenu(){
    if(page==Home){
        Camera c{0,0,83};
        auto home=center(c,w.home(0));
        c.x+=899-home.x+11*sinf(time*.07f);c.y+=412-home.y;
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
        text(230,800,291,"WINDOWS   /   v1.18.0",14,muted,3);
        text(1060,831,310,"A B N E R    /    E M P I R E S",15,paper,3,2);
        return;
    }
    box({0,0,1440,900},bg);
    motif(84,79,30,gold);text(142,78,715,"Found a civilization",41,paper,2);
    if(teams&&humans==2)
        button({946,55,262,44},opposing?"Hotseat   /   Opponents":"Hotseat   /   Allies",[&]{opposing=!opposing;},2,
               "Choose whether the two local players share a team or each command with an AI partner.");
    button({1228,55,148,44},"Back    Esc",[&]{page=Home;});
    line(64,141,1376,141);box({64,177,449,538},navy);
    float y=219;
    auto row=[&](string label,string value,Fn fn){
        text(90,y,162,label,17,muted,1);button({254,y-24,229,49},value+"     >",std::move(fn));
        y+=65;
    };
    const int cols=widths[mapSize],rows=heights[mapSize];
    row("World size",string(sizes[mapSize])+"    "+num(cols)+" × "+num(rows),[&]{mapSize=(mapSize+1)%MapSizes;});
    row("Geography",climates[climate],[&]{climate=(climate+1)%3;});
    row("Format",teams?"Two allied pairs":num(players)+" independent",[&]{
        if(teams){players=2;teams=false;}else if(players==4)teams=true;else ++players;
        humans=min(humans,players);
    });
    row("Local players",humans==1?"Single player":num(humans)+" hotseat",[&]{humans=humans%players+1;});
    row("Rival skill",skillNames[skill],[&]{skill=(skill+1)%3;});
    line(90,536,482,536);
    text(90,574,390,"Starting positions",18,gold,1);
    text(90,603,385,"You and your rivals each receive a random nation and a hidden capital. The map is generated when you begin.",18,paper,0,0,98);
    // A compass and an illustrative route, never a preview of the actual world.
    box({552,177,823,538},ink);
    constexpr float cx=963.5f,cy=378;
    for(int i=-8;i<=8;++i)line(cx+i*48,178,cx+i*48,566,ed,1,.32f);
    for(int i=-4;i<=4;++i)line(553,cy+i*48,1374,cy+i*48,ed,1,.32f);
    for(int side:{-1,1}){
        for(int j=0;j<171;++j){
            float x=189+j*1.25f;
            float wave=sinf(x*.023f)*42+sinf(x*.047f)*9;
            if(j%9<4)dot(cx+side*x,cy+side*(wave+18),.85f,mint,0,.69f);
        }
        for(int band=0;band<3;++band)for(int j=0;j<66;++j){
            float x=262+j*1.6f,v=cy-side*(119+band*10+3*cosf(j*pi/11));
            line(cx+side*x,v,cx+side*(x+1.6f),cy-side*(119+band*10+3*cosf((j+1)*pi/11)),ed);
        }
    }
    for(float r:{115.f,124.f,143.f,166.f})dot(cx,cy,r,ed,1,r==166?.55f:1.f);
    for(int n=0;n<120;++n){
        float angle=pi*n/60,u=cosf(angle),v=sinf(angle),r=n%5?137.f:128.f;
        line(cx+u*r,cy+v*r,cx+u*143,cy+v*143,n%5?ed:gold,n%5?1.f:1.6f);
    }
    motif(cx,cy,119,gold);
    dot(cx,cy,14,ink);dot(cx,cy,13,gold,2);
    dot(cx,cy,5,mint,0,.8f+.2f*sinf(time*1.8f));
    text(cx-20,cy-165,40,"N",20,gold,2,1);text(cx-20,cy+165,40,"S",20,gold,2,1);
    text(cx-186,cy,40,"W",20,gold,2,1);text(cx+146,cy,40,"E",20,gold,2,1);
    text(555,600,817,"Uncharted world",37,paper,2,1);
    text(556,660,815,num(cols*rows)+" HEXES     /     120 ROUNDS     /     "+(mapSize>=3?"WRAPS EAST AND WEST":"BOUNDED MAP"),16,mint,3,1);
    border({552,177,823,538});
    string tip=teams?"Allies share sight and victory from the start. ":"Your scouts reveal the land around them. ";
    if(teams&&humans==2)tip+=(opposing?"Each local player has a computer partner.":"The two local players are allies.");
    else tip+="Discover a rival's border or units to open relations.";
    text(65,772,843,tip,19,muted,0,0,75);
    button({994,766,381,67},"Begin campaign    Enter",[&]{if(haveSave)show(Overwrite);else{beginCampaign();}},1,"",19);
}
void Client::adjust(){
    float right=hidden?1440.f:1098.f;
    if(overview)cam.r=fit();
    float ww=worldWidth()*cam.r,hh=worldHeight()*cam.r;
    float span=w.cols*1.73205080757f*cam.r;
    cam.period=w.wraps()&&!overview&&span>=right+2*cam.r?w.cols:0;
    cam.pivot=right/2;
    if(cam.period)cam.x=cam.pivot+std::remainder(cam.x-cam.pivot,span);
    else cam.x=ww<right?(right-ww)/2+cam.r:clamp(cam.x,right-ww+cam.r,cam.r);
    float floorY=cam.r<=44?742.f:814.f;
    cam.y=hh<=floorY-82?(floorY+82-hh)/2+cam.r:clamp(cam.y,floorY-hh+cam.r,82+cam.r);
}
void Client::focus(int i){
    if(i<0)return;
    aim=-1;wheelTarget=0;selection=i;overview=false;target=-1;detachment=-1;groupPage=0;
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
// Name a potential benefit even on empty ground. Active figures in the
// inspector use the same modifiers as the campaign forecast and income.
static string terrainBenefit(const Tile& t){
    const Ground g=ground(t);
    switch(t.terrain){
    case 0:case 4:{
        if(t.pop)return t.terrain==0?"City on grassland   /   +1 base food":"Coastal city   /   Port site";
        string yield=t.terrain==0?"+1 food":"+1 credit";
        if(t.disaster)return "Crisis   /   Field income paused";
        if(g.food||g.credits)return "Staffed   /   "+yield+" per turn";
        return (t.owner<0?"Claim and staff   /   ":"Staff this hex   /   ")+yield;
    }
    case 1:return t.pop&&!t.army?"Garrison for +2 forest DEF":"Forest cover   /   +2 DEF";
    case 2:return t.pop&&!t.army?"Garrison for +3 DEF, +1 sight":"High ground   /   +3 DEF, +1 sight";
    case 3:
        if(t.disaster)return "Crisis   /   +2 ATK from dunes";
        if(t.resource==DuneGold)return (t.improvement==Quarry?"+5 credits":"+2 credits")+string("   /   +2 ATK from dunes");
        if(t.resource==DuneOasis)return t.improvement==Crops?"+4 food   /   +2 ATK from dunes":"+2 food   /   +2 ATK from dunes";
        return "Strike from here   /   +2 ATK";
    case 5:return g.defense==3?"Tundra   /   +3 DEF, fortified +2":"Tundra   /   +1 DEF, +3 if fortified";
    default:return "Fishery   /   +2 food for a coastal city";
    }
}
// Show the combined income on developed dunes, including both layers and
// the current trade bonus. Only expose route-dependent totals to the owner.
static string mapBenefit(const World& w,int i){
    const auto& t=w.tiles[i];
    if(t.terrain!=3||t.pop||t.disaster||t.owner!=w.active)return terrainBenefit(t);
    auto y=output(w,i);
    // Food and work accrue at the district's city, not the field.
    if(t.resource==DuneOasis)y.food+=2;
    if(t.improvement==Crops)y.food+=2;
    if(t.improvement==SolarFarm)y.work+=3;
    string line;
    if(y.money)line+="+"+num(y.money)+" cr  ";
    if(y.ore)line+="+"+num(y.ore)+" ore  ";
    if(y.food)line+="+"+num(y.food)+" food  ";
    if(y.work)line+="+"+num(y.work)+" work  ";
    if(y.science)line+="+1 sci  ";
    if(y.culture)line+="+1 culture  ";
    return line.empty()?terrainBenefit(t):line+" /  +2 ATK";
}
#include "campaign_results.inl"
#include "standings.inl"
#include "settlement.inl"
#include "city_overview.inl"
#include "project_marks.inl"
static void lockMark(Client& ui,float x,float y){
    ui.dot(x,y-2,3.8f,muted,1.7f);
    ui.box({x-6,y-1,12,8},muted);
    ui.dot(x,y+2.5f,1.3f,ink);
}
void Client::board(){
    int s=w.active;auto& c=w.civ[s];auto y=income(w,s);
    int hovered=pick(cam,mouse.x,mouse.y);if(!w.inside(hovered))hovered=-1;
    float width=hidden?1440.f:1098.f;
    rt->PushAxisAlignedClip({0,80,width,817},D2D1_ANTIALIAS_MODE_ALIASED);
    drawAtlas(rt,fonts.Get(),w,cam,s,selection,panel==None?hovered:-1,time);
    routeHint.clear();
    Gathering group;
    if(gathering)group=gatherArea(false);
    else if(aim<0&&(!w.inside(selection)||w.tiles[selection].ship!=s)&&panel==None&&mouse.x<width&&mouse.y>=80&&mouse.y<817)mapOrders(hovered);
    drawMinis(rt,fonts.Get(),w,cam,s,selection,panel==None?hovered:-1,time,detachment,&transit);
    navalOrders(hovered);
    if(aim>=0&&w.inside(selection))aimOverlay(hovered);
    else if(gathering)drawGather(group);
    else if(panel==None)detailsAt(hovered);
    rt->PopAxisAlignedClip();
    box({0,0,1440,80},bg);line(0,80,1440,80,ed);
    motif(41,39,24,colors[s]);text(80,31,163,nations[s],22,paper,2);
    text(80,57,180,string(eras[c.era])+" age",14,muted,1);
    int index=0;
    auto stat=[&](string name,string amount,Color col,string hint){
        float x=242+index++*139.f;line(x,19,x,61);
        constexpr benefitsArt::Mark marks[]={benefitsArt::Coin,benefitsArt::Ingots,benefitsArt::Flask,benefitsArt::Portico};
        bool marked=index<=4;
        if(marked)benefitsArt::draw(*this,marks[index-1],x+21,25,8);
        text(x+(marked?35.f:15.f),25,marked?100.f:120.f,name,13,muted,1);
        text(x+15,52,122,amount,18,col,1);
        hits.push_back({{x,4,139,68},nullptr,hint});
    };
    stat("CREDITS",num(c.money)+"  "+sign(y.money),gold,"Net each turn after upkeep. 1 credit per 6 supply. Tanks use 3, guns 2, other soldiers 1.");
    stat("ORE",num(c.ore)+"  "+sign(y.ore),paper,"Iron, foundries and highland cities supply construction and military stock.");
    stat("SCIENCE",sign(y.science),0x99dffc,"Research per turn. Technology unlocks better tools for all five victory paths.");
    stat("CULTURE",num(c.culture)+"  "+sign(y.culture),0xd5a9fd,"Spend 10 culture with I to claim a tile. Hold influenced land and sustain culture income to win.");
    stat("FAVOR",num(c.favor),mint,"Diplomatic reputation from aid and cooperation. Press V for the agreements that count toward Concord.");
    stat("CIVIC ORDERS",num(w.ap)+" / "+num(actionCount(w,s)),w.ap?mint:muted,"Land, government and city actions use civic orders. Every soldier and worker can move even when these run out.");
    button({1099,18,133,43},"Guide    ?",[&]{show(Guide);});
    button({1245,18,172,43},"Menu    Esc",[&]{show(Pause);});
    if(gathering&&!hidden)gatherPanel(group);
    if(!gathering&&!hidden){
        box({1098,81,342,736},navy);line(1098,80,1098,817);
        inspector();
    }
    if(!hidden&&aim<0){
        const char* labels[]={"Cities     C","Research  R","Relations  D","Policies    P","Victory    V","Units      U"};
        const Panel dest[]={Cities,Study,Foreign,Domestic,Goals,Roster};
        int issues=cityAttention(w);
        auto alert=raceAlert(w,s);
        int urgent=urgentRelation(w);
        for(int k=0;k<6;++k){
            auto item=dest[k];Rect nav=cam.r<=44?Rect{11+121.f*k,749,115,43}:Rect{18,100+49.f*k,130,42};
            string title=labels[k],hint;
            if(item==Cities&&issues){
                title="Cities  "+num(issues)+"    C";
                hint="Review cities with repairs, deployment limits, low loyalty or empty queues.";
            }
            if(item==Cities&&w.civ[s].mobilized){
                title=issues?"War  "+num(issues)+"    C":"War mode  C";
                hint="Your cities are training troops. Press F6 to resume normal queues.";
            }
            if(item==Foreign&&urgent>=0&&!w.links[s][urgent].war){
                int left=w.links[s][urgent].peace;
                bool offer=w.links[urgent][s].offer!=0;
                title=offer?"Offer    D":"Pact  "+num(left)+"    D";
                hint=string(nations[urgent])+(offer?" has sent a proposal.":" peace expires in "+num(left)+(left==1?" round.":" rounds."));
            }
            if(item==Goals&&alert.side>=0){
                title="Race  "+num(alert.percent)+"%   V";
                hint=raceMessage(alert)+". Press V to compare outcomes.";
            }
            button(nav,title,[=]{show(item);},hint.empty()?0:1,hint,15);
        }
        int ready=0;
        for(auto& t:w.tiles)if(t.owner==s&&t.ready>=0)++ready;
        if(ready)button(cam.r<=44?Rect{737,749,118,43}:Rect{18,396,130,42},"New  "+num(ready)+"     N",[&]{arrival();},2,"Visit cities where troops or workers just finished training.");
        if(w.inside(selection)&&w.tiles[selection].side()==s)
            button(cam.r<=44?Rect{737,696,118,43}:Rect{18,ready?445.f:396.f,130,42},"Gather    G",[&]{beginGather();},2,
                   "Drag over troops to use their moves to gather here. Includes last guards. Workers stay.",15);
        if(c.research>=0&&cam.r>44){
            auto& tech=techs[c.research];
            int eta=max(1,(scienceCost(w,c.research)-c.studied+y.science-1)/max(y.science,1));
            box({18,730,254,66},bg,.95f);border({18,730,254,66});
            text(32,754,157,tech.name,16,paper,1);
            text(188,754,69,num(eta)+" turns",14,mint,1,2);
            meter(32,775,224,c.studied,scienceCost(w,c.research),mint);
            hits.push_back({{18,730,254,66},[&]{show(Study);},"Change research. Progress carries over."});
        }
        if(cam.r>44&&cam.r<140&&w.inside(hovered)&&mouse.x>152&&mouse.x<width&&mouse.y>80&&mouse.y<817&&panel==None){
            auto& t=w.tiles[hovered];
            if(t.seen&(1<<s)){
                string info=terrainNames[t.terrain];
                if(t.resource&&(!w.uncharted||visible(w,s,hovered)))info+="  /  "+string(resourceNames[t.resource]);
                if(visible(w,s,hovered)){
                    int figure=pickFigure(t,cam,hovered,mouse.x,mouse.y);
                    if(figure>=0)info+="  /  "+num(troops(t,figure))+" "+(troops(t,figure)==1?singleNames[figure]:unitNames[figure]);
                    else if(t.army)info+="  /  "+num(t.army)+(t.army==1?" troop":" troops");
                    if(wallTier(t))info+=t.wallHit?"  /  Under siege":"  /  Walls "+num(wallLayers(t))+"/"+num(wallTier(t));
                    else if(!t.army&&t.owner>=0&&t.terrain!=6)info+="  /  Exposed";
                    if(t.ship>=0&&shipVisible(w,s,hovered))info+="  /  "+string(projects[t.vessel].name)+"  "+num(t.hull)+" hull";
                    if(t.mine>=0)info+="  /  Naval mine";
                    if(t.road())info+="  /  Road";
                    if(t.raid)info+="  /  Raided";
                    if(t.owner>=0)info+="  /  "+string(nations[t.owner]);
                    else if(t.camp>=0)info+="  /  "+string(nations[t.camp])+" on neutral land";
                    if(t.disaster)info+="  /  Disaster "+num(t.disaster);
                }else info+="  /  Unobserved";
                bool live=visible(w,s,hovered);
                // Remembered terrain does not disclose present occupants.
                bool below=mouse.y<174&&mouse.x>257&&mouse.x<845;
                float top=below?686.f:96.f;
                box({261,top,580,live?60.f:35.f},bg,.94f);
                text(273,top+17,556,info,15,paper,1,1);
                if(live){
                    bool founding=detachment==Settler&&w.inside(selection)&&w.tiles[selection].side()==s;
                    text(273,top+41,556,founding?settlementHint(w,hovered)+(t.terrain==1?" / +2 DEF":t.terrain==2?" / +3 DEF, +1 sight":""):mapBenefit(w,hovered),15,mint,1,1);
                }
            }
        }
    }
    if(!gathering&&aim<0){
        button({width-222,749,42,43},"–",[=]{zoom(.8f,{width/2,450});});
        button({width-174,749,42,43},"+",[=]{zoom(1.25f,{width/2,450});});
        button({width-126,749,105,43},overview?"Return   M":"Atlas   M",[&]{mapToggle();});
    }
    box({0,817,1440,83},bg);line(0,817,1440,817);
    text(23,843,174,"ROUND   "+num(w.round)+" / 120",16,gold,1);
    text(23,871,170,cities(towns(w,s))+"   "+num(land(w,s))+" hexes",15,muted);
    button({207,836,146,45},hidden?"Show   Space":"Hide   Space",[&]{hidden=!hidden;adjust();});
    auto& history=w.log[s];
    int enemy=-1;string wars;
    for(int r=0;r<w.players;++r)if(w.links[s][r].war){
        if(enemy<0)enemy=r;else wars+=", ";
        wars+=nations[r];
    }
    if(enemy>=0){
        box({380,821,412,27},0x49222c);
        text(389,835,399,string("AT WAR    ")+nations[s]+" vs "+wars,15,red,2);
        if(!routeHint.empty())text(803,836,310,routeHint,14,gold,1);
        else{
            auto& relation=w.links[s][enemy];
            int waiting=relation.warStart+truceDelay-w.round;
            string hint=waiting>0?"Talks in "+num(waiting)+(waiting==1?" round":" rounds"):w.links[enemy][s].offer==2?"Truce offered":"Peace talks open";
            text(803,836,310,string(nations[enemy])+"    /    "+hint+"    D",14,gold,1);
        }
    }else text(380,836,735,!routeHint.empty()?routeHint:history.empty()?"":history.front(),16,routeHint.empty()?paper:gold,1);
    if(aim>=0){
        if(aim==PatrolBoat)text(380,872,727,fleetHint(w.tiles[selection]),15,gold,1);
        else{
            int radius=isAir(aim)?flightRange(w.tiles[selection],aim):fireRange(w,s,aim);
            string name=isAir(aim)?projects[aim].name:aim==Ranger?"Archer volley":skills[aim];
            text(380,872,727,name+"    /    Range "+num(radius)+"    /    Click a marked target"+(aim==Bombers||aim==Rocket?"    /    Gold shows the blast area":""),16,gold,1);
        }
        button({1120,832,297,55},"Cancel targeting    Esc",[&]{aim=-1;message.clear();},1);
        return;
    }
    if(gathering){
        text(380,872,727,"Left-drag around troops and release to gather    /    Right-click or Esc to cancel",15,paper);
        button({1120,832,297,55},"Cancel gather     Esc",[&]{gathering=false;},1);
        return;
    }
    hits.push_back({{367,819,738,32},[&]{show(Archives);},"Open campaign journal"});
    if(enemy>=0)hits.push_back({{380,821,727,27},[=]{rival=enemy;show(Foreign);},"Open Relations to negotiate peace. J opens the campaign journal."});
    int remaining=remainingMoves();
    button({380,853,172,36},remaining?num(remaining)+" ready    Tab":"All done",remaining?Fn([&]{nextUnit(-1);}):Fn{},remaining?2:0,
        "Jump to the next army or worker awaiting a move. Each unit may move once per turn.",15);
    bool canHold=w.inside(selection)&&w.tiles[selection].side()==s&&deployable(w.tiles[selection],detachment);
    bool fortified=false,exploring=false;
    if(w.inside(selection)&&detachment<Worker&&w.tiles[selection].army){
        const auto& army=w.tiles[selection];
        int selected=militaryMask(army,detachment);
        exploring=selected&&(army.exploring&selected)==selected;
        fortified=selected&&(army.fortified&selected)==selected;
        if(fortified||exploring)canHold=false;
    }
    bool held=canHold&&!readyCount(w.tiles[selection],detachment);
    button({562,853,136,36},held?"Release    S":"Hold    S",canHold?Fn([&]{toggleHold();}):Fn{},held?2:0,
        "Skip the selected group for this turn. You can still move it manually. Troops and workers hold separately.",15);
    if(w.inside(selection)&&w.tiles[selection].side()==s&&w.tiles[selection].army&&detachment<Worker){
        button({709,853,146,36},fortified?"Release    K":"Fortify    K",[&]{toggleFortify();},fortified?2:0,
               "Fortified troop types defend this hex with +2 defense and skip turn reminders until released or moved.",15);
        button({866,853,239,36},exploring?"Stop exploring    X":"Auto explore    X",[&]{autoExplore();},exploring?2:0,
               exploring?"Stop exploring. K fortifies this position.":"Move now if ready, then at turn end. Seeks unseen land without claiming it or attacking. Leaves the origin if all march.",15);
    }else if(w.inside(selection)&&w.tiles[selection].ship==s)text(714,871,394,fleetHint(w.tiles[selection]),15,mint);
    else text(714,871,394,detachment==Worker?"Right-click to move    /    Shift to pave":"Right-click to move",14,muted);
    button({1120,832,127,55},"Review",[&]{requestEnd(true);},0,
        "Check ready units and automatic worker costs. Enter reviews outstanding orders.",16);
    button({1256,832,161,55},"End turn",[&]{endTurn();},1,
        "Shift + Enter finishes immediately. Unused moves expire and automatic orders run.",18);
}
static string operationHelp(int p);
#include "field_panels.inl"
#include "city_works.inl"
#include "defense.inl"
void Client::popup(){
    hits.clear();
    if(panel==ReviewMoves){reviewMoves();return;}
    if(panel==Incoming){incoming();return;}
    box({0,0,1440,900},0x020c13,.76f);
    box({188,93,1064,714},bg);border({188,93,1064,714});box({188,93,1064,3},gold);
    constexpr const char* titles[]={"","Field guide","City production","Research","Foreign relations","Domestic policy","Paths to victory","Campaign journal","Battle council","Campaign","Your cities","City jobs","Replace campaign?","Train units","Field roster","","City works & supplies","","Veteran training","World standings","Ships, aircraft & space"};
    static_assert(sizeof(titles)/sizeof(*titles)==Operations+1);
    text(229,154,616,titles[panel],34,paper,2);
    if(panel==Goals||panel==Study)button({846,131,224,42},"World standings    V",[&]{show(Standings);},2);
    if(panel==Standings)button({846,131,224,42},"Victory rules    V",[&]{show(Goals);},2);
    if(panel==Train)button({818,131,250,42},"Ships, aircraft & space    F4",[&]{show(Operations);},2,"",15);
    if(panel==Operations&&!selectCarrier())button({818,131,250,42},"Train land units    T",[&]{show(Train);},2,"",15);
    button({1084,131,129,42},"Back   Esc",[&]{panel=None;});
    line(228,201,1212,201);
    int s=w.active;
    switch(panel){
    case Industry:projectsPanel();queuePanel();break;
    case Train:trainPanel();queuePanel();break;
    case Roster:roster();break;
    case Works:cityWorks();break;
    case Promotions:veteranPanel();break;
    case Study:studies();break;
    case Foreign:relations();break;
    case Domestic:policies();break;
    case Goals:milestones();break;
    case Standings:standings();break;
    case Operations:operations();if(!selectCarrier())queuePanel();break;
    case Guide:tutorial();break;
    case Conflict:fightPanel();break;
    case Cities:cityOverview();break;
    case Archives:{
        std::vector<string> entries;
        const auto& history=w.log[s];
        for(size_t first=0;first<history.size();){
            size_t next=first+1;
            while(next<history.size()&&history[next]==history[first])++next;
            entries.push_back(history[first]+(next-first>1?"   (x"+num(int(next-first))+")":""));
            first=next;
        }
        const int pages=max(1,(int(entries.size())+10)/11);
        for(int i=0;i<11&&journalPage*11+i<int(entries.size());++i){
            float y=243+42.f*i;
            if(!(i%2))box({228,y-21,984,42},navy);
            text(249,y,940,entries[journalPage*11+i],17,i<3?paper:muted);
        }
        text(230,744,452,"Campaign journal    /    "+num(journalPage+1)+" of "+num(pages),17,muted,1);
        button({846,719,174,48},"Newer",journalPage?Fn([&]{--journalPage;}):Fn{});
        button({1035,719,174,48},"Older",journalPage+1<pages?Fn([&]{++journalPage;}):Fn{});
        break;
    }
    case Overwrite:
        text(230,275,959,"Starting a new world replaces the current autosave.",25,paper,2);
        text(230,338,902,"Your manual archive stays available. To keep the current turn, return to the menu and continue, then save an archive first.",19,muted,0,0,106);
        button({230,524,355,57},"Replace and begin",[&]{beginCampaign();},1);
        break;
    case Labor:{
        auto& town=w.tiles[selection];
        int people=1+town.pop/4;
        auto q=num(people),b=num(2*people);
        string effects[]={"Standard food, work and income","+"+b+" food, -"+q+" work","+"+b+" work, -"+q+" food",
            "+"+b+" science, -"+q+" income","+"+b+" culture, -"+q+" income"};
        text(230,245,975,cityName(town)+"    /    "+num(town.pop)+" population    /    "+
            (inWarMode(w,town)?"War mode manages jobs. Saved assignment shown below.":"Spend one order to reassign residents."),19,muted);
        for(int i=0;i<5;++i){
            float y=300+i*74.f;
            if(town.jobs==i){
                box({230,y,277,54},slate);border({230,y,277,54},mint);
                text(230,y+27,277,jobs[i],17,mint,1,1);
            }else action({230,y,277,54},jobs[i],Workforce,selection,i);
            text(550,y+27,640,effects[i],19,paper);
        }
        text(230,713,955,inWarMode(w,town)?"Engineers use spare food. Farmers cover shortages. F6 restores your saved jobs and queues.":
            "Every four residents add another specialist. Watch the food bar to avoid starvation.",17,gold);
        break;
    }
    case Pause:{
        text(232,244,927,"Round "+num(w.round)+"    /    "+sizes[w.sizeIndex()]+"    /    "+climates[w.climate]+"    /    "+skillNames[w.difficulty]+" rivals",18,muted,1);
        button({230,304,454,55},"Resume campaign",[&]{panel=None;},1);
        button({230,375,454,55},"Save manual archive    F5",[&]{toast(save(w,manual())?"Campaign archived.":"Could not save archive.");});
        button({230,446,454,55},"Load manual archive    F9",fs::exists(readPath(true))?Fn([&]{open(true);}):Fn{});
        button({230,517,454,55},"Campaign journal    J",[&]{show(Archives);});
        button({230,588,454,55},"Save and return to title",[&]{if(save(w,autosave())){haveSave=true;page=Home;panel=None;titleScene();}else toast("Save failed. Campaign still open.");});
        button({230,659,454,55},"Save and exit",[&]{SendMessage(hwnd,WM_CLOSE,0,0);});
        text(737,328,431,"A record of your reign",23,gold,2);
        text(737,373,424,"Empires autosaves after each handoff. A manual archive is separate and stays until you replace it. Loading an archive returns to that turn.",18,muted,0,0,166);
        text(737,598,424,"Local play    /    Abner Empires 1.18.0",16,mint,1);break;
    }
    default:break;
    }
}
void Client::addProject(int project){
    removeSlot=-1;
    auto reason=enqueue(w,selection,project);
    if(!reason.empty())toast(reason);
}
void Client::queuePanel(){
    auto& t=w.tiles[selection];
    const int count=queueSize(t),rate=output(w,selection).work;
    line(229,664,1211,664);
    const bool wartime=inWarMode(w,t);
    text(229,685,224,string(wartime?"PAUSED QUEUE    ":"CITY QUEUE     ")+num(count)+" / 5",15,gold,1);
    string tip="Click a building or batch above to add it. Select a slot twice to remove it.";
    if(count==5)tip="Queue full. Select a slot twice to remove it, or let the current project finish.";
    int missing=deploymentShortfall(w,selection);
    bool ready=deploymentReady(w,selection);
    if(missing)tip=deploymentHint(w,selection)+(ready?". Training is complete. The queue resumes at turn end.":" before the batch finishes to prevent a delay.");
    else if(ready&&!t.damage)tip="Space available. Deployment is free at turn end. The next project gets the turn's work.";
    if(wartime){
        int active=activeProject(w,t);
        tip="War mode    /    "+string(projects[active].name)+"    "+num(activeWork(w,t))+"/"+num(workCost(w,active))+" work    /    "+
            (t.damage?"Needs repairs":missing?deploymentHint(w,selection):"F6 resumes this queue");
    }
    if(removeSlot>=0)tip=removeSlot?"Select the same slot again to remove it. Other projects keep their order.":
        "Canceling the active project loses its work. Click the first slot again to confirm.";
    text(456,685,754,tip,15,removeSlot>=0||missing?gold:muted,0,2);
    int turns=t.damage;
    bool delayed=rate<=0;
    for(int idx=0;idx<5;++idx){
        int id=queuedProject(t,idx);
        Rect slot{229+198.f*idx,706,190,73};
        bool confirm=idx==removeSlot;
        Color accent=confirm?red:!id?ed:idx?paper:mint;
        box(slot,id&&slot.has(mouse)?slate:id&&!idx?0x123b39:navy);
        border(slot,(confirm||(!idx&&id))?accent:ed);
        text(slot.x+12,727,165,num(idx+1)+"    "+(id?projects[id].name:"Open"),16,id?accent:muted,1);
        if(!id)continue;
        int remaining=max(0,workCost(w,id)-(idx?0:t.works));
        if(rate&&remaining)turns+=max(1,(remaining+rate-1)/rate);
        if(!idx&&missing)delayed=true;
        string eta=delayed?(idx?"Waiting":"On hold"):"~"+num(turns)+(turns==1?" turn":" turns");
        if(!idx&&missing)eta=t.damage?"After repairs":ready?"Need space":!rate?"No work":num(turns)+(turns==1?" turn":" turns")+" / full";
        if(!idx&&ready&&!missing)eta=t.damage?"After repairs":"Deploys at end";
        int marks=confirm?0:projectMarks(*this,id,slot.x+154,757,7.f);
        text(slot.x+12,757,marks?122.f:168.f,confirm?"Confirm removal":wartime?(!idx?num(t.works)+" work saved":"Paused"):delayed||(!idx&&ready)?eta:string(idx?"Finish  ":"Now  ")+eta,14,confirm?red:idx?muted:mint,1);
        hits.push_back({slot,[=]{
            if(removeSlot!=idx){removeSlot=idx;return;}
            auto reason=cancelProject(w,selection,idx);
            removeSlot=-1;
            if(!reason.empty())toast(reason);
        },""});
    }
}
#include "command_panel.inl"
void Client::studies(){
    auto& c=w.civ[w.active];int rate=income(w,w.active).science;
    text(230,231,644,"Science  "+sign(rate)+" / turn     "+num(c.studied)+" saved     /     "+(redirect?"Select a new active topic":"Click a topic to add it in order"),16,muted);
    button({888,213,154,36},"Add to queue",[&]{redirect=false;removeSlot=-1;},redirect?0:2);
    button({1050,213,162,36},"Research now",[&]{redirect=true;removeSlot=-1;},redirect?2:0,"Switch the current topic. Science carries over. Later topics must still meet their prerequisites.");
    for(int k=0;k<TechCount;++k){
        float x=229.f+499*(k%2),y=258.f+58*(k/2);Rect r{x,y,482,52};
        auto& item=techs[k];string why=redirect?check(w,Research,k):queueTechCheck(w,k);
        int slot=-1;for(int n=0;n<5;++n)if(queuedTech(c,n)==k)slot=n;
        bool known=c.knows(k),able=why.empty()&&slot<0;
        box(r,slot==0?0x154940:r.has(mouse)&&able?slate:navy);box({x,y,3,52},slot>=0?mint:able?gold:ed);
        text(x+15,y+15,203,item.name,17,able||slot>=0?paper:muted,1);
        string state=known?"Discovered":slot==0?"Researching":slot>0?"Queued   "+num(slot+1):able?num(scienceCost(w,k))+" science":why;
        text(x+215,y+15,250,state,14,slot>=0||known?mint:able?gold:muted,1,2);
        text(x+15,y+36,451,item.effect,14,muted);
        hits.push_back({r,able?Fn([=]{
            string error=redirect?act(w,Research,k):enqueueTech(w,k);
            if(!error.empty())toast(error);
            removeSlot=-1;redirect=false;
        }):Fn{},able?"":state});
    }
    line(229,664,1211,664);
    text(229,685,262,"RESEARCH QUEUE     "+num(researchSize(c))+" / 5",15,gold,1);
    text(490,685,720,removeSlot<0?"Click a slot twice to remove it. Estimates include earlier topics.":"Click again to confirm. Saved science carries over.",15,removeSlot<0?muted:gold,0,2);
    int cost=-c.studied,turns=0;
    for(int n=0;n<5;++n){
        int id=queuedTech(c,n);
        Rect slot{229+198.f*n,706,190,73};
        bool confirm=removeSlot==n;
        Color accent=confirm?red:id<0?ed:n?paper:mint;
        box(slot,slot.has(mouse)&&id>=0?slate:navy);border(slot,accent);
        text(slot.x+10,728,172,num(n+1)+"   "+(id<0?"Open":techs[id].name),15,id<0?muted:accent,1);
        if(id<0)continue;
        cost+=scienceCost(w,id);
        turns=max(turns+1,(cost+max(1,rate)-1)/max(1,rate));
        text(slot.x+10,754,172,confirm?"Remove?":!rate?"Stalled":num(turns)+(turns==1?" turn":" turns"),15,confirm?red:gold,1);
        hits.push_back({slot,[=]{
            if(!confirm){removeSlot=n;return;}
            auto why=cancelTech(w,n);removeSlot=-1;if(!why.empty())toast(why);
        },"Remove only if later topics still have their prerequisites."});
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
    text(230,746,970,"A full city loses 2 loyalty per turn. Residences and walls each offset 1. Unrest cuts yields below 35.",16,paper);
}
void Client::relations(){
    int s=w.active;
    int k=0;
    for(int i=0;i<w.players;++i)if(i!=s&&w.met(s,i)){
        button({229.f+331*k++,229,318,48},string(nations[i])+(w.ally(s,i)?"   /   Ally":!towns(w,i)?"   /   Defeated":w.links[i][s].war?"   /   AT WAR":w.links[i][s].offer?"   /   Offer":w.links[s][i].peace&&w.links[s][i].peace<=2?"   /   Pact ending":""),[=]{rival=i;confirmWar=false;},i==rival?2:0);
    }
    if(!k){
        motif(720,379,90,gold);
        text(229,538,982,"No foreign contacts yet",32,paper,2,1);
        text(229,602,982,"Explore beyond your borders to meet another nation.",19,mint,1,1);
        text(229,641,982,"Spot a border, a land unit or a ship. You can then negotiate here.",18,muted,0,1);
        return;
    }
    if(k<w.players-1)text(229.f+331*k,253,318,num(w.players-1-k)+" still undiscovered",16,muted,1,1);
    int r=rival;auto& p=w.links[s][r];
    text(230,326,744,p.war?string(nations[s])+"  vs  "+nations[r]+"     /     AT WAR":string(nations[r])+"    /    "+(towns(w,r)?cities(towns(w,r)):"Defeated"),26,p.war?red:colors[r],2);
    text(966,326,239,"Opinion    "+sign(p.opinion),18,p.opinion<0?red:mint,1,2);
    auto duration=[](int n){return num(n)+(n==1?" turn":" turns");};
    string borders=w.ally(s,r)?"Allied":p.war?"Military only":p.open?"Open "+duration(p.open):"Closed";
    text(230,371,977,"Borders    "+borders+"     /     Trade   "+duration(p.trade)+"     /     Peace   "+duration(p.peace)+"     /     Embargo   "+duration(p.embargo)+"     /     Intel   "+duration(p.intel),16,p.open?mint:muted,1);
    if(confirmWar){
        text(230,465,979,"Declare war on "+string(nations[r])+"?",32,red,2,1);
        text(230,529,979,"One civic order. Lose 22 opinion. Trade, passage and pending offers end.",19,paper,1,1);
        text(230,569,979,"Troops can cross visible empty fields. You can ask for a truce after three rounds.",18,muted,0,1);
        button({343,642,356,57},"Cancel",[&]{confirmWar=false;},2);
        action({739,642,356,57},"Confirm declaration",DeclareWar,r,0,1);
        return;
    }
    int incoming=w.links[r][s].offer;
    bool negotiation=incoming||p.offer;
    bool diplomatic=!w.ally(s,r)&&towns(w,r);
    int elapsed=w.round-p.warStart;
    bool rivalOffer=w.links[r][s].offer==2;
    const char* labels[]={"Trade route",p.war?(rivalOffer?"truce":w.human(r)?"Offer truce":"Make peace"):"Peace pact","Send aid    35 cr","Embargo","Spy    45 cr","Sabotage    55 cr"};
    const char* effects[]={"Income for 10 rounds. No passage included.","Block attacks and conversion for 8 rounds.","Gain 12 opinion and 2 favor with a rival.","End trade for six rounds. Lose 12 opinion.","Reveal territory for 4 rounds and steal research.","Damage the capital and halve its work. Lose 20 opinion."};
    for(int i=0;i<6;++i){
        float x=230+498.f*(i%2),y=404+79.f*(i/2);
        bool accept=i<2&&w.links[r][s].offer==i+1;
        auto choice=Action(Trade+i);
        bool truce=p.war&&choice==Peace;
        string desc=effects[i];
        if(choice==Peace&&p.peace)
            desc=p.brokered?"You proposed this pact. Add trade and passage for Concord.":
                w.links[r][s].brokered?"Rival proposed this pact. Offer your own when it expires.":
                "Offer a new pact for Concord when this one expires.";
        if(truce){
            auto why=check(w,Peace,r);
            if(!why.empty())desc=why;
            else desc="End the war and block attacks for 8 rounds.";
        }
        if(!p.war&&!p.embargo&&!w.ally(s,r)&&!w.human(r)&&towns(w,r)&&
           ((choice==Trade&&!p.trade)||(choice==Peace&&!p.peace))){
            int threshold=choice==Trade?-10:3;
            if(choice==Peace&&!w.civ[s].knows(Philosophy))desc="Research Philosophy to sign a peace pact.";
            else if(p.opinion<threshold){
                int gifts=(threshold-p.opinion+11)/12;
                desc="Needs "+sign(threshold)+" opinion. "+num(gifts)+(gifts==1?" aid payment":" aid payments")+" would cost "+num(35*gifts)+" credits.";
            }
        }
        bool danger=(choice==Sanction||choice==Sabotage)&&!w.human(r)&&!p.war&&
            p.opinion-grievance(choice)<=outrage&&check(w,choice,r).empty();
        if(danger)desc="Declares war on you at "+sign(max(-50,p.opinion-grievance(choice)))+" opinion.";
        string prefix=accept?"Accept    ":incoming&&i<2&&!p.war&&check(w,choice,r).empty()?"Counter    ":"";
        action({x,y,479,44},prefix+labels[i],choice,r,0,accept||truce?1:0);
        text(x,y+60,482,desc,15,danger?red:truce?gold:muted, danger?1:0);
    }
    string deal="Trade + open borders";
    if(incoming==3)deal="Accept    "+deal;
    else if(incoming&&!p.war&&!p.open)deal="Counter    "+deal;
    else if(p.open)deal="Open borders    /    "+duration(p.open);
    action({230,641,479,44},deal,OpenBorders,r,0,incoming==3?1:2,"Both nations get 10 rounds of trade and passage. A new deal refreshes an existing trade route.");
    if(negotiation)action({728,641,232,44},incoming?"Decline offer":"Withdraw offer",DeclineOffer,r);
    else text(728,663,232,p.war?"Trade suspended":p.embargo?"Under embargo":!diplomatic?"":p.open?"Reciprocal":w.human(r)?"Mutual consent":"Needs 0 opinion",15,muted,1,1);
    if(!p.war&&diplomatic){
        auto why=check(w,DeclareWar,r);
        button({975,641,232,44},"Declare war...",why.empty()?Fn([&]{confirmWar=true;}):Fn{},0,why.empty()?"Review the consequences first.":why);
    }
    string war=!towns(w,r)?"Defeated. No remaining capital.":w.ally(s,r)?"Permanent ally. Attacks are blocked for the campaign.":
        p.war?"War began in round "+num(p.warStart)+"    /    "+(elapsed<truceDelay?"Negotiations open in "+num(truceDelay-elapsed)+(truceDelay-elapsed==1?" round":" rounds"):
            rivalOffer?"A truce is on the table. Select Accept.":p.offer==2?"Waiting for a reply. Combat is still possible.":"Negotiations open. Peace costs one civic order."):
        p.peace&&p.peace<=2?"Peace expires in round "+num(w.round+p.peace)+". Protect your border. You can negotiate a new pact after expiry.":
        p.peace?"Peace for "+num(p.peace)+" rounds. Attacks, embargoes, conversion and sabotage are blocked.":
        "Closed borders. A trade route alone grants income. Attack only after reviewing the declaration of war.";
    if(!p.war&&diplomatic){
        if(negotiation){
            int terms=incoming?incoming:p.offer;
            string name=terms==1?"Trade only, 10 rounds":terms==2?"Peace, 8 rounds":"Trade and reciprocal passage, 10 rounds";
            war=string(incoming?"Incoming offer    /    ":"Awaiting reply    /    ")+name+". Other terms replace this offer.";
        }else if(p.open)war="Open both ways. Choose a destination beyond visible, empty foreign land. Stopping inside requires an attack.";
        else if(!p.embargo&&!p.peace)war="Trade alone keeps borders closed. Trade + open borders grants both sides passage for 10 rounds.";
    }
    text(230,716,976,war,16,gold,1);
    text(230,751,972,p.war?(w.human(r)?string("Both players must agree. Attacking again cancels a pending offer."):
        elapsed>=warFatigue?"Your opponent is ready for peace at any opinion.":"AI accepts at -10 opinion or better once talks open, or at any opinion from round "+num(p.warStart+warFatigue)+"."):diplomatic&&(p.open||incoming==3||p.offer==3)?"Troops, workers and settlers can cross. Cities and occupied tiles block passage. War or embargo cancels the deal.":
        p.intel?"Intelligence    /    "+string(wins[w.civ[r].focus])+" ambition    /    "+num(w.civ[r].money)+" credits":
        w.human(r)?"Human partners accept proposals here. Trade and peace together earn 1 favor per turn.":
        "AI trade needs -10. Pacts need +3 and Philosophy. Provoking AI to -30 can start a war.",16,muted);
}
void Client::tutorial(){
    const char* headers[]={"Your first three turns","Reading the atlas","Building a nation","Treaties and beliefs","Winning a battle","Five ways to win","Workers and armies","Inspecting a tile","City works and supply","Army training","Terrain and exploration","Production and selection","Land tactics","Fleet orders","Aircraft and carriers","Developing dunes","Walls and War mode"};
    const char* lines[][3]={
        {"Select your capital. Press B or T to queue five buildings or unit batches. The governor fills idle cities. R queues up to five technologies. Choose Writing to unlock academies.",
        "Tab finds ready groups. S holds one turn. K fortifies. Enter reviews orders. G there guards ready groups. End turn or Shift + Enter finishes immediately.",
        "Train a settler with T. Hover to check spacing and coast access. Stay three hexes from cities. Buy neutral land with L for 12 credits or use I for 10 culture, then found the city."},
        {"Deep blue hexes are unknown. Dim land is remembered. Spot a border, unit or ship to meet a nation. D opens relations. J records first contact. Writing unlocks surveys.",
        "Owned relics add 1 culture each turn toward Influence. Visiting gives no loot. Wheat feeds cities, iron yields ore and crystals aid research. C finds visible resources.",
        "Drag to pan. Scroll to zoom. On Grand and Epic you can circle east or west. M opens the atlas. H returns home. Space hides the sidebar. C shows cities. J opens the journal."},
        {"B opens buildings. Choose Can build to hide locked projects. Upgrades need the previous tier, research and population 2 or 3. Disaster protection has no size limit.",
        "Every six supply costs one credit per turn. Tanks use three, guns two, other soldiers one. Running a deficit with no cash shrinks armies.",
        "High taxes, crowding and disasters lower loyalty. A Disaster shelter shortens crises. Its Weather network upgrade protects the entire district, including water."},
        {"D negotiates trade between capitals. Connected cities can borrow +2 credits, +2 science or +1 culture per turn. Add open borders for 10 rounds of passage.",
        "Use P for taxes, government and beliefs. A republic creates culture. Build a sanctuary, then right-click a nearby rival tile to convert it over several orders.",
        "D opens truce talks after 3 rounds at war. AI accepts at -10 opinion or better, or any opinion after 6. Peace lasts 8 rounds. Philosophy unlocks peacetime pacts."},
        {"Right-click visible rival land to attack in any age. Check D for peace or allies. Each attack ends trade and costs 22 opinion, even if you lose.",
        "Unguarded workers and settlers surrender without a fight. Capturing them starts a war. Esc cancels the declaration. Escort your own civilians with troops.",
        "Take command to play four minutes in 3D. Secure posts or destroy the HQ. Combat is against an AI garrison. A completed result changes the campaign. Withdrawal cancels the sortie."},
        {"Press V for targets and V again to compare known nations. Dominion needs all original capitals. Partners share victory. Round 120 ends in a draw if no one qualifies.",
        "Prosperity needs thriving cities and net income. Influence needs land gained through culture and steady culture income. Hold both targets for three consecutive turns.",
        "For Concord, avoid war and maintain trade, passage and peace. Propose at least one active pact. For Starfarer, guide a colony ship from your original capital until it arrives."},
        {"T trains troops. N finds new groups. W finds workers. Right-click a friendly force to combine, or press G and drag a box. Early armies can hold 3 troops.",
        "Shift + right-click to pave a route for 8 credits per new road. Roads halve travel cost on linked tiles and share land with farms, mines or sawmills in either order.",
        "Upgrade Barracks to Garrison, then Military academy. New local troops gain +1 attack and defense. The national army limit rises to 6, then 9 with Steel and 12 with Engines."},
        {"Double-click or press Z to see a tile up close. Hover over workers, troops, cities or resource markers for details. Scroll in and out around the pointer.",
        "Keys 1 to 7 select a type. 0 selects the army. Right-click to send those with moves left. Ctrl leaves a guard. Shift sends one. Open land stays neutral when you camp.",
        "A hollow shield means no defenders. Green marks friendly moves, white neutral camps, gold paving and red attacks. A rallies adjacent reserves and leaves one guard."},
        {"W finds a worker. F shows local jobs. Each worker has three builds and one move. Improve this or an adjacent hex for 8 credits, or add 3 work to a nearby city building.",
        "O automates workers. F toggles one city. Pave a road or connect two active ports. A partner with the same upgrade can meet its population requirement.",
        "Buy shore water with L. Select a worker with 6 and right-click the water to approach its shore. Choose Build fishery for +2 food. Navigation unlocks ports."},
        {"Win contested battles to reach rank 10. E selects traits at ranks 1-3 and shows automatic bonuses at 5, 7 and 10. Siege strikes and empty occupations earn no ranks.",
        "U finds armies with training available. Splitting keeps traits. A merger averages rank by troop count, keeping the larger group's choices up to the new rank.",
        "Q uses a troop type's special skill. In solo play, incoming attacks pause at the threatened tile. B braces a garrison or raises city militia. D accepts the current defense."},
        {"Select troops and press X to explore. Pick just scouts with 2 or the whole army with 0. They move now if ready, then at turn end. X stops. K fortifies.",
        "Home pride adds +1 attack and defense per army on its own land. Forests give +2 defense, highlands +3 and extra sight, dunes +2 attack. K fortifies.",
        "A soldier or worker on owned fields adds 1 food on grass or 1 credit on coast. Train in cities. Use G to gather troops or A to rally adjacent reserves."},
        {"T shows units you can train here. Choose All units for missing requirements. Hover over a unit for tactics and counters. F4 opens ships, aircraft and the space program.",
        "Press Tab to switch filters, Page Up or Page Down to browse, then 1–8 to queue a card. All services share the five slots shown at the bottom.",
        "On the map, click a figure or press [ and ] to cycle only the groups on its tile. 1–5 pick the original soldiers, 6 picks workers, 7 settlers and 0 the whole army. U lists forces."},
        {"Read the selected unit’s ability in the side panel. Q prepares a response, targets a marked tile or explains an automatic benefit. Brace spearmen against cavalry and use shield guards against volleys.",
        "Q fires archers up to 2 hexes or artillery up to 3. Steel extends bows to 3. Engines and Computing extend artillery to 4 and 5. Rockets hit at range 4–6, then reload for a turn.",
        "Escort rams and walkers into cities. Supply columns extend marches on linked roads. Combat engineers restore raided links and cut temporary trails. Mobile radar extends nearby air defenses."},
        {"Build a Port by open water, then a Harbor and Naval station. F4 queues ships. F3 finds a ready vessel. Right-click to sail or attack. Check the ship panel for its range.",
        "Transport troops with Q, then click an adjacent friendly shore. Up to three ready soldiers embark, marines first. Next to a vacant beach, use Q again to land. Sinking loses all cargo.",
        "Q directs tenders to repair, privateers to raid, minelayers to lay mines and destroyers to clear them. Q and click your submarine to dive. Destroyers detect submerged boats within two hexes."},
        {"At an airfield, use F4 and choose Aircraft. Click the mission button or Shift + its number to fly. Observation planes survey fog. Bombers hit seven hexes. Interceptors patrol automatically.",
        "An air transport sends up to three ready foot troops to an operational friendly airstrip. Train airborne infantry to drop on visible vacant land within four hexes. Arrivals cannot move again this turn.",
        "Next to your airbase, select a carrier and use Q to embark two existing fighters or torpedo bombers. F4 opens the deck. Fly or sail each turn. All aircraft aboard are lost if sunk."},
        {"Claim gold for 2 credits per turn. A mine adds 3 more credits and 2 ore. Gold runs out after 42 productive turns. An oasis gives 2 food and a farm adds 2 more.",
        "Writing unlocks trading posts for 2 credits per turn plus 1 per trade route, up to 4. Raids pause them. Electricity unlocks solar farms for 3 work per turn.",
        "W finds a worker. Press F to develop nearby dunes. Add a road alongside any project. Replacing a project costs 8 credits and keeps the road. Auto keeps existing projects."},
        {"Build Walls with B. Upgrade to a Bastion with Steel and a Citadel with Engines. Each layer stops a land assault, even with no guards. A quiet turn repairs one layer.",
        "A siege gives you a turn to reinforce. C lists threatened cities first. Send troops, rally with A or use Muster. After the last layer, an empty city can fall on the next attack.",
        "F6 mobilizes all cities for land training. They favor defense near threats and attack elsewhere. F6 again restores civilian projects and jobs. No war is declared."}
    };
    constexpr int chapters=sizeof(headers)/sizeof(*headers);
    static_assert(chapters==sizeof(lines)/sizeof(*lines));
    for(int i=0;i<chapters;++i)button({228,213+34.5f*i,291,32},headers[i],[=]{guide=i;},guide==i?2:0,"",15);
    text(568,266,633,headers[guide],27,gold,2);
    for(int i=0;i<3;++i){
        float y=321+i*112.f;
        text(568,y+11,44,"0"+num(i+1),16,mint,3);
        text(610,y,585,lines[guide][i],18,paper,0,0,107);
    }
    button({568,701,221,48},guide==chapters-1?"Return":"Next chapter",[&]{if(guide==chapters-1)panel=None;else ++guide;},1);
    text(840,725,363,"F5   Archive      /      F9   Restore",15,muted,3,2);
}
void Client::fightPanel(){
    bool reserve=reserveOrder(attackOrder),one=singleOrder(attackOrder);
    auto f=forecast(w,selection,target,detachment,reserve,one);
    auto& t=w.tiles[target];auto& source=w.tiles[selection];
    auto why=check(w,attackOrder,selection,target,detachment);
    string place=t.pop?cityName(t):string(terrainNames[t.terrain])+" "+num(w.hexNumber(target));
    text(230,243,960,place+"    /    "+(t.side()<0?string("Independent"):string(nations[t.side()])+(t.camp>=0?" camp on neutral land":"")),23,paper,2);
    int n=min(sentCount(source,detachment,attackOrder),armyLimit(w,w.active)),stay=source.army-n;
    string attack="Attack    "+num(f.attack),defense="Defense    "+num(f.defense);
    if(homePride(source))attack+="    /    Home +1";
    if(hasGeneral(w,source)&&n==12)attack+="    /    General +1";
    if(homePride(t))defense="Home +1    /    "+defense;
    if(hasGeneral(w,t))defense="General +1    /    "+defense;
    text(230,299,451,attack,20,mint,1);
    const bool siege=wallHolds(t);
    text(729,299,478,siege?"Walls    "+num(wallLayers(t))+" / "+num(wallTier(t))+" layers":t.army?defense:"Unguarded",20,t.army?red:gold,1,2);
    if(siege)meter(230,336,976,wallLayers(t),wallTier(t),gold);
    else meter(230,336,976,f.attack,f.attack+f.defense);
    string behind=stay?num(stay)+(stay==1?" stays behind":" stay behind"):source.camp>=0?"Camp moves out":source.pop?cityName(source)+" will be exposed":"Your tile will be exposed";
    if(siege)behind="Troops stay in place";
    text(230,379,974,why.empty()?num(n)+" "+(detachment<0?(n==1?"troop":"troops"):n==1?singleNames[detachment]:unitNames[detachment])+" attacking    /    "+num(t.army)+" defending    /    "+behind:why,17,stay?muted:gold);
    if(siege){
        action({230,422,306,58},"Break one wall layer",attackOrder,selection,target,1);
        text(564,419,642,"Spend the selected troops' move to break one layer. Neither army loses troops or gains a rank. The city gets a turn to respond before another assault.",18,paper,0,0,105);
        text(230,550,976,wallLayers(t)>1?"Keep up the siege each turn. A quiet turn lets the city repair one layer.":
            "Last layer. After the defender's turn, attack again to fight the garrison or occupy the city.",17,gold,1);
    }else if(t.army){
        const auto launch=ground(source),cover=ground(t);
        string groundInfo=launch.attack?"Dunes +2 ATK     /     ":"";
        groundInfo+=terrainNames[t.terrain];
        groundInfo+=cover.defense?" +"+num(cover.defense)+" base DEF":"   /   No cover";
        if(t.fortified)groundInfo+="     /     Fortified +2 DEF";
        if(t.terrain==1||t.terrain==2)groundInfo+="     /     Both sides per unit     Rangers +2    Tanks -3";
        text(230,572,974,groundInfo,16,gold,1);
        action({230,422,306,58},"Auto-resolve    "+num(f.odds)+"%",attackOrder,selection,target);
        action({565,422,306,58},"Delegate    "+num(min(98,f.odds+12))+"%   /   12 cr",reserve?DelegateReserve:one?DelegateOne:Delegate,selection,target);
        button({900,422,306,58},"Take command    3D",why.empty()?Fn([&]{commandBattle();}):Fn{},why.empty()?1:0,why,18);
        text(230,500,306,"Totals include home pride, terrain, counters and ranks.",17,muted,0,0,85);
        text(565,500,306,"Pay for tactical support to improve odds and reduce losses.",17,muted,0,0,85);
        text(900,500,306,"Lead a four-minute battle. Hold posts or destroy their HQ.",17,muted,0,0,85);
    }else{
        const bool civilians=t.workers||t.settlers;
        bool declares=t.side()>=0&&!w.ally(w.active,t.side())&&!w.links[w.active][t.side()].war;
        action({230,422,306,58},civilians?(declares?"Capture and declare war":"Capture civilians"):"Occupy    /    Move in",attackOrder,selection,target,1);
        text(563,422,618,civilians?"Capture "+civilianNames(t)+" without combat. Your troops move in and the captives can work or move next turn.":
            "No troops defend this tile. Move in without a fight or casualties.",18,muted,0,0,106);
    }
    if(t.side()>=0&&why.empty()){
        auto& p=w.links[w.active][t.side()];
        string consequence=string(p.war?"AT WAR":"DECLARES WAR")+"   /   "+nations[t.side()]+"    /    Opinion  "+sign(p.opinion)+"  to  "+sign(max(-50,p.opinion-22));
        if(p.trade)consequence+=p.open?"     /     Ends trade and passage":"     /     Ends trade";
        if(p.offer||w.links[t.side()][w.active].offer)consequence+="     /     Cancels offers";
        text(230,604,974,consequence,17,red,1);
        text(230,634,974,"Attacking uses the troops’ move even on defeat. Esc cancels without spending it.",16,muted);
    }
    line(230,661,1206,661);
    if(detachment==Gun||detachment==Ranger||detachment==Rocket){
        action({230,697,310,51},detachment==Ranger?"Volley":skills[detachment],Special,selection,target,2,skillHelp[detachment]);
        text(568,701,628,"Fire without advancing. Range "+num(fireRange(w,w.active,detachment))+" hexes. Declare war first. One defender always survives.",16,muted,0,0,67);
        return;
    }
    action({230,697,310,51},"Convert    10 culture",Convert,selection,target);
    bool danger=t.owner>=0&&!w.human(t.owner)&&!w.links[w.active][t.owner].war&&
        w.links[w.active][t.owner].opinion-grievance(Convert)<=outrage&&check(w,Convert,selection,target).empty();
    text(568,701,628,danger?"Conversion costs 6 opinion. This rival will declare war on you.":"A sanctuary can convert nearby land. Each attempt costs 6 opinion. Repeated pressure can bring a tile into your nation.",16,danger?red:muted,0,0,67);
}
void Client::show(Panel p){
    aim=-1;
    if((p==Industry||p==Train||(p==Operations&&!selectCarrier()))&&(!w.inside(selection)||w.tiles[selection].owner!=w.active||!w.tiles[selection].pop)){toast("Select one of your cities to produce.");return;}
    if(p==Foreign){
        confirmWar=false;
        if(rival==w.active||!w.met(w.active,rival)){
            rival=w.active;
            for(int i=0;i<w.players;++i)if(i!=w.active&&w.met(w.active,i)){rival=i;break;}
        }
        int priority=urgentRelation(w);
        if(priority>=0&&!w.links[w.active][rival].war)rival=priority;
    }
    if(p==Promotions&&(!w.inside(selection)||w.tiles[selection].side()!=w.active||!w.tiles[selection].army)){
        toast("Select one of your armies for veteran training.");return;
    }
    if(p==Guide)guide=0;
    if(p==Study){redirect=false;removeSlot=-1;}
    if(p==Industry||p==Train||p==Operations)removeSlot=-1;
    if(p==Train)trainingPage=0;
    if(p==Operations)switchOperations(selectCarrier()||readySorties(w.tiles[selection])?1:0);
    if(p==ReviewMoves)reviewTypes=0;
    if(p==Roster)rosterPage=rosterTypes=0;
    if(p==Cities)cityPage=0;
    if(p==Archives)journalPage=0;
    if(p==Works){
        if(!w.inside(selection)||w.tiles[selection].side()!=w.active||(!w.tiles[selection].workers&&!w.tiles[selection].pop)){
            toast("Choose a city or a worker to manage local projects.");return;
        }
        replaceSite=-1;worksPage=0;worksForecast=workerPlans(w);
    }
    panel=p;
}
void Client::saveTurn(){
    if(save(w,autosave()))haveSave=true;
    else toast("Autosave failed. Use F5 to retry a manual archive.");
}
void Client::enter(){
    aim=-1;transit={};gathering=hidden=overview=false;panel=None;message.clear();newest=-1;wheelTarget=0;
    trainingFilter.fill(0);
    if(w.winner>=0){page=Finished;return;}
    page=Map;cam.r=95;focus(capital(w,w.active));
}
void Client::open(bool archive){
    if(!load(w,readPath(archive))){toast("Cannot load this save. Try another archive.");return;}
    greeted=w.contacts;panel=None;message.clear();
    if(w.humans>1&&w.winner<0)page=Pass;
    else enter();
}
void Client::endTurn(){
    if(!w.human(w.active)||panel==Incoming)return;
    transit={};outgoing=w.active;panel=None;message.clear();newest=-1;defenseResult.clear();yieldTo=-1;
    saveTurn(); // Recovery point if the game closes during an incoming attack.
    runOpponents(false);
}
void Client::runOpponents(bool resume){
    int skipped=0;
    while(w.winner<0){
        if(!resume)advance(w);
        if(w.winner>=0||w.human(w.active))break;
        if(computerUntilAttack(w,threat,resume)){
            // An unescorted civilian in the field has no defense decision.
            const auto& victim=w.tiles[threat.to];
            if(!victim.pop&&!victim.army&&(victim.workers||victim.settlers)){
                auto lost=civilianNames(victim);
                if(act(w,threat.action,threat.from,threat.to,threat.kind).empty()){
                    defenseResult=string(nations[w.active])+" captured "+lost+" at hex "+num(w.hexNumber(threat.to))+". See J for details.";
                    resume=true;continue;
                }
            }
            // Continue the same planner budget. Cities and escorts still pause.
            if(w.active==yieldTo&&emptyField(w.tiles[threat.to])&&
               act(w,threat.action,threat.from,threat.to,threat.kind).empty()){
                ++skipped;
                defenseResult=num(skipped)+(skipped==1?" more empty tile fell to ":" more empty tiles fell to ")+nations[yieldTo]+". See J on your turn.";
                resume=true;continue;
            }
            hidden=overview=false;cam.r=120;focus(threat.to);panel=Incoming;
            return;
        }
        resume=false;
    }
    saveTurn();
    if(w.winner<0&&w.humans>1&&outgoing!=w.active)page=Pass;
    else if(w.winner<0&&w.tiles[selection].side()==w.active){
        target=-1;
        if(detachment>=0&&!troops(w.tiles[selection],detachment))detachment=-1;
    }else enter();
    if(page==Map&&!defenseResult.empty())toast(defenseResult);
}
void Client::order(Action request,int i,int j){
    Action a=baseOrder(request);
    bool worker=a==MoveWorker||a==MoveSettler||a==Pave;
    bool movement=a==March||worker||a==AdvanceLine||(a==Assault&&w.inside(j)&&!w.tiles[j].army&&!wallHolds(w.tiles[j]));
    Tile stationed{};
    std::vector<int> path;
    if(movement&&w.inside(j)){
        stationed=w.tiles[j];
        path=marchPath(w,i,j,moveRange(w,i,worker?Worker:detachment,request),worker);
    }
    string error=act(w,request,i,j,a==Improve?-1:detachment);
    if(!error.empty()){toast(error);return;}
    transit={};
    if(movement){
        transit.stationed=stationed;
        transit.path=std::move(path);
        if(transit.path.empty())transit.path={i,j}; // port crossing
        transit.began=GetTickCount64();
        auto& q=w.tiles[j];auto& m=transit.moving;
        m.owner=w.active;m.army=q.army-stationed.army;m.workers=q.workers-stationed.workers;m.settlers=q.settlers-stationed.settlers;
        for(int k=Scout;k<Worker;++k)m.specialists[k-1]=troops(q,k)-troops(stationed,k);
    }
    if(a==Workforce||a==Build||a==Research||a==Assault||a==Delegate||a==Convert||a==Special)panel=None;
    if(movement||((a==Assault||a==Delegate||a==Convert)&&w.tiles[j].side()==w.active)){
        selection=j;
        if(w.tiles[j].pop)toast(cityName(w.tiles[j])+" selected.");
    }
    if(a==AdvanceLine||a==March){
        auto& origin=w.tiles[i];
        string left=origin.army?num(origin.army)+" left behind.":origin.owner<0?"Camp vacated.":origin.pop?cityName(origin)+" is exposed.":"Origin exposed.";
        toast(string(w.tiles[j].owner<0?"Neutral land. No claim. ":a==March?"Marched. ":"Claimed land for 12 credits. ")+num(transit.moving.army)+" moved. "+left);
    }
    if(a==Rally||(a==March&&stationed.army)){
        auto& stack=w.tiles[a==Rally?i:j];
        toast("Combined force    /    "+num(stack.army)+" troops    /    "+num(fieldAttack(w,stack))+" field attack"+
             (a==March&&!w.tiles[i].army&&w.tiles[i].owner==w.active?"    /    Origin exposed":""));
    }
    if(a==MoveWorker)toast("Worker moved. F opens nearby projects and city assistance.");
    if(a==MoveSettler)toast("Settler arrived. "+settlementHint(w,j));
    if(a==Special||a==Improve||a==Rush||a==Pave||a==BuyLand||a==InfluenceLand)toast(w.log[w.active].front());
    if((a==Muster||a==Rush)&&w.tiles[i].ready>=0)detachment=w.tiles[i].ready;
    if(a==Build&&trainedKind(j)>=0)toast(cityName(w.tiles[i])+" is training "+string(projects[j].name)+".");
    if(detachment>=0&&!troops(w.tiles[selection],detachment))detachment=-1;
    if(a==Assault||a==Delegate||a==Settle)toast(w.log[w.active].front());
    if(a==Peace||a==Trade||a==OpenBorders||a==DeclineOffer||a==DeclareWar){
        confirmWar=false;
        toast(w.log[w.active].front());
    }
    if(a==Convert&&w.tiles[j].owner!=w.active)toast("Border influence    "+num(w.tiles[j].influence)+" / "+num(50+(w.tiles[j].pop?w.tiles[j].loyalty:0)));
    if(w.winner>=0){enter();saveTurn();}
}
void Client::engage(int j,bool shift,bool ctrl){
    if(!w.inside(selection)||!w.inside(j)||j==selection)return;
    if(w.uncharted&&!visible(w,w.active,j)){
        toast("Move to the edge of your sight or send a scout to explore.");return;
    }
    if(w.tiles[selection].ship==w.active){
        auto why=sail(w,selection,j);
        if(!why.empty()){toast(why);return;}
        if(w.tiles[j].ship==w.active)selection=j;
        else toast(w.log[w.active].front());
        return;
    }
    if(w.tiles[selection].side()!=w.active){toast("Select your troops first.");return;}
    if(!visible(w,w.active,j)&&!w.tiles[j].openLand()&&w.tiles[j].side()!=w.active){toast("Scout this area to see other nations.");return;}
    if(detachment==Worker&&w.tiles[j].terrain==6){
        int stop=workerShore(w,selection,j);
        if(stop<0){toast("Workers stay on land. Reach an adjacent shore or connect ports first.");return;}
        if(stop!=selection){
            auto why=check(w,MoveWorker,selection,stop);
            if(!why.empty()){toast(why);return;}
            order(MoveWorker,selection,stop);
        }
        if(w.distance(stop,j)>1){toast("On the way to shore. Continue next turn or use Auto for owned water.");return;}
        selection=j;detachment=-1;target=-1;
        toast(w.tiles[j].owner!=w.active?"Worker on shore. Claim the water before building.":w.tiles[j].improvement==Fishery?"This sea tile already supplies food.":"Worker on shore. Choose Build fishery for 8 credits.");
        return;
    }
    bool worker=detachment>=Worker;
    Routes reach(w,selection,moveRange(w,selection,detachment,mapAction(j,shift,ctrl)),worker);
    int end=marchStop(j,reach,detachment==Worker&&shift);
    auto request=mapAction(end,shift,ctrl);
    if(baseOrder(request)==Assault){
        auto reason=check(w,request,selection,j,detachment);
        if(!reason.empty()&&!check(w,Convert,selection,j).empty()){toast(reason);return;}
        const auto& dest=w.tiles[j];
        if(reason.empty()&&!dest.army&&!dest.pop&&(dest.workers||dest.settlers)&&
           dest.side()>=0&&w.links[w.active][dest.side()].war){
            order(request,selection,j);return;
        }
        attackOrder=request;target=j;show(Conflict);
        return;
    }
    order(request,selection,end);
    if(end!=j&&selection==end)toast("First leg complete. Continue next turn when these units can move again.");
}
void Client::click(Pt p,bool right){
    transit={};
    if(gathering){gathering=false;return;}
    if(!right)for(auto it=hits.rbegin();it!=hits.rend();++it)if(it->rect.has(p)){
        auto fn=it->fn;if(fn)fn();else if(!it->tip.empty())toast(it->tip);
        return;
    }
    if(panel==ReviewMoves&&right&&p.x<(hidden?1440:1098)&&p.y>=80&&p.y<=817&&
       (center(cam,selection).y>620?p.y>158:p.y<742))panel=None;
    if(panel!=None||page!=Map||p.y<80||p.y>817||(!hidden&&p.x>=1098))return;
    int j=pick(cam,p.x,p.y);if(!w.inside(j))return;
    if(aim>=0){fireAt(j);return;}
    if(right){engage(j,!testing&&(GetKeyState(VK_SHIFT)&0x8000),!testing&&(GetKeyState(VK_CONTROL)&0x8000));return;}
    if(!(w.tiles[j].seen&(1<<w.active))){toast("Uncharted land. Expand or use Survey.");return;}
    selection=j;target=-1;detachment=-1;groupPage=0;
    if(overview||cam.r<=44)focus(j);
    else if(w.tiles[j].side()==w.active)selectKind(pickFigure(w.tiles[j],cam,j,p.x,p.y));
}
void Client::key(int k){
    transit={};
    if(aim>=0){
        if(k==VK_ESCAPE||k=='Q'){aim=-1;message.clear();return;}
        if(k!=VK_SPACE&&k!=VK_LEFT&&k!=VK_RIGHT&&k!=VK_UP&&k!=VK_DOWN)aim=-1;
    }
    if(gathering){
        if(k==VK_ESCAPE||k=='G'){
            gathering=false;
            if(drag==4){drag=0;ReleaseCapture();}
        }
        return;
    }
    if(panel==Incoming){
        if(k=='Y')yieldFields();
        else if(k=='D')defend(false);
        else if(k=='B')defend(true);
        return;
    }
    if(page==Map&&k==VK_F6&&(panel==None||panel==Cities||panel==Industry||panel==Train||panel==Operations||panel==Labor)){
        toggleWarMode(w);cityPage=0;removeSlot=-1;
        toast(w.civ[w.active].mobilized?"War mode on. All cities train troops. C shows progress.":"War mode off. City queues and jobs resumed.");
        return;
    }
    if(panel==ReviewMoves){
        if(k==VK_F3){nextShip();return;}
        if(k==VK_F4){nextAirbase();return;}
        if(k=='C'){show(Cities);return;}
        if(k=='G'){guardReady(true);return;}
        if(k=='K'){if(remainingMoves())toggleFortify();return;}
        if(k=='X'){if(remainingMoves()&&detachment>=0&&detachment<Worker)autoExplore();return;}
        if(k=='S'){if(remainingMoves())toggleHold();return;}
        if(k==VK_ESCAPE)panel=None;
        else if(k==VK_RETURN)endTurn();
        else if(k==VK_TAB||k=='W'||(k>='1'&&k<='7')){
            panel=None;nextUnit(k==VK_TAB?-1:k=='W'?Worker:shortcut(k));
        }
        return;
    }
    if(panel!=None){
        if(k==VK_ESCAPE)panel=None;
        else if(panel==Industry&&k==VK_TAB)availableBuildingsOnly=!availableBuildingsOnly;
        else if((panel==Train||panel==Operations)&&productionKey(k))return;
        else if(panel==Roster&&(k==VK_TAB||k=='W'))nextUnit(k=='W'?Worker:-1);
        else if(panel==Roster&&(k==VK_NEXT||k==VK_PRIOR))rosterTypes+=k==VK_NEXT?1:-1;
        else if(k=='O'&&panel==Works)toggleAuto();
        else if(k=='V'&&(panel==Study||panel==Goals||panel==Standings))show(panel==Standings?Goals:Standings);
        else if(k==VK_F4&&(panel==Industry||panel==Train))show(Operations);
        else if(k==VK_F3&&panel==Operations)nextShip();
        else if(k=='T'&&(panel==Industry||panel==Operations))show(Train);
        else if(k=='B'&&(panel==Train||panel==Study||panel==Operations))show(Industry);
        else if(k=='R'&&(panel==Industry||panel==Train))show(Study);
        return;
    }
    if(page==Pass){if(k==VK_RETURN)enter();return;}
    if(page==Home){if(k==VK_RETURN){if(haveSave)open(false);else page=Setup;}return;}
    if(page==Setup){
        if(k==VK_ESCAPE)page=Home;
        if(k==VK_RETURN){if(haveSave)show(Overwrite);else{beginCampaign();}}
        return;
    }
    if(page==Finished){if(k=='R'){replaySetup();return;}if(k==VK_ESCAPE||k==VK_RETURN){page=Home;titleScene();}return;}
    switch(k){
    case VK_RETURN:
        if(!testing&&(GetKeyState(VK_SHIFT)&0x8000))endTurn();
        else requestEnd();
        break;
    case 'S':toggleHold();break;
    case 'K':toggleFortify();break;
    case 'X':autoExplore();break;
    case 'E':show(Promotions);break;
    case 'Q':if(detachment==Ranger&&!testing&&(GetKeyState(VK_SHIFT)&0x8000))order(Special,selection,selection);else doSpecial();break;
    case VK_F3:nextShip();break;
    case VK_F4:
        if(selectCarrier()||(w.inside(selection)&&w.tiles[selection].owner==w.active&&w.tiles[selection].pop))show(Operations);
        else nextAirbase();
        break;
    case 'F':show(Works);break;
    case 'O':toggleAuto();break;
    case VK_ESCAPE:show(Pause);break;
    case 'C':show(Cities);break;
    case 'U':show(Roster);break;
    case 'T':show(Train);break;
    case 'W':nextUnit(Worker);break;
    case 'G':if(!drag)beginGather();break;
    case 'A':order(Rally,selection,0);break;
    case 'L':order(BuyLand,selection,0);break;
    case 'I':order(InfluenceLand,selection,0);break;
    case 'N':arrival();break;
    case VK_TAB:nextUnit(-1);break;
    case '0':case '1':case '2':case '3':case '4':case '5':case '6':case '7':selectKind(shortcut(k));break;
    case VK_OEM_4:case VK_OEM_6:
        if(w.inside(selection)&&w.tiles[selection].side()==w.active)for(int n=1;n<=Units;++n){
            int u=((detachment<0&&k==VK_OEM_4?0:detachment)+(k==VK_OEM_4?-n:n)+Units)%Units;
            if(troops(w.tiles[selection],u)){selectKind(u);break;}
        }
        break;
    case 'R':show(Study);break;
    case 'B':show(Industry);break;
    case 'P':show(Domestic);break;
    case 'D':show(Foreign);break;
    case 'V':show(Goals);break;
    case 'Y':order(Survey,selection,0);break;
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
    if(panel!=Conflict||!w.tiles[target].army||wallHolds(w.tiles[target])||!check(w,attackOrder,selection,target,detachment).empty())return;
    auto path=root/L"Theater.exe";auto f=forecast(w,selection,target,detachment,reserveOrder(attackOrder),singleOrder(attackOrder));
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
    auto pointer=[&](UINT msg,Pt p){
        SendMessage(hwnd,msg,0,MAKELPARAM(lroundf(dx+p.x*scale),lroundf(dy+p.y*scale)));
    };
    haveSave=false;render();expect(window!=nullptr,"Direct2D window rendering");photo(L"title.png");
    click({266,528});expect(page==Setup,"New campaign from Home");
    render();photo(L"setup.png");
    click({351,284});render();expect(climate==1&&w.climate==0,"Geography changes without generating the map");
    click({351,284});render();click({351,284});render();click({1070,786});
    expect(page==Map&&w.uncharted&&selection==w.home(0)&&!w.met(0,1),"Uncharted campaign opens at the assigned capital");
    expect(ReportSeats(w).count==1&&ReportSeats(w).unmet==3,"Only our nation is identified at the start");
    photo(L"map.png");
    engage(w.home(1));auto blindReply=message;
    engage(w.index(0,0));expect(message==blindReply&&message.find("scout")!=string::npos&&selection==w.home(0),"Right-click cannot probe hidden cities or shorelines");
    message.clear();
    key('D');photo(L"unmet.png");expect(panel==Foreign&&rival==w.active,"No diplomacy before exploration");key(VK_ESCAPE);
    key('V');photo(L"blind-goals.png");key('V');photo(L"blind-standings.png");key(VK_ESCAPE);
    {
        int i=-1;
        for(int j=0;j<w.endIndex();++j)if(visible(w,0,j)&&w.distance(j,selection)==2&&w.tiles[j].terrain!=6){i=j;break;}
        expect(i>=0,"Neutral ground for encounter");
        auto& scout=w.tiles[i];scout.camp=2;scout.army=1;scout.specialists[Scout-1]=1;sight(w);render();
        expect(w.met(0,2)&&greeted[0]==4&&rival==2&&ReportSeats(w).count==2&&message.find("First contact")!=string::npos,"Scout encounter announces the new nation");
        mouse={-100,-100};photo(L"contact.png");
        key('D');photo(L"contact-relations.png");expect(panel==Foreign&&rival==2,"Relations opens on the new contact");key(VK_ESCAPE);
        saveTurn();open(false);render();
        expect(w.uncharted&&w.met(2,0)&&!w.met(0,1)&&message.empty(),"Resume restores contacts without repeating greetings");
    }
    page=Setup;panel=None;teams=true;humans=2;render();click({1051,78});render();
    expect(opposing,"Choose opposing human players without picking a nation or start");
    beginCampaign();render();
    expect(w.human(w.active)&&w.first==1&&!w.met(1,2)&&w.met(1,0)&&w.human(2),"Two hotseat players start on opposing teams with unknown rivals");
    key(VK_RETURN);key(VK_ESCAPE);endTurn();render();
    expect(page==Pass&&w.active==2,"Private handoff to the second human");
    photo(L"private.png");key(VK_RETURN);render();
    expect(selection==w.home(2)&&w.met(2,3)&&!w.met(2,1),"Second human begins at their own capital with allied sight");
    teams=opposing=false;humans=1;
    // Fixed geography keeps the remaining city, movement and combat scenarios reproducible.
    start(w,51703,0,4,1,false,1,1);enter();render();
    click({1310,590});expect(panel==Industry,"Production controls");photo(L"production.png");click({976,623});expect(w.tiles[selection].governor,"Governor enabled");
    click({350,274});
    expect(w.tiles[selection].project==Farm&&panel==Industry,"Assign terraces and keep production open");
    key('T');render();click({391,331});
    for(UINT event:{WM_LBUTTONDOWN,WM_LBUTTONUP,WM_LBUTTONDBLCLK,WM_LBUTTONUP})pointer(event,{848,331});
    expect(queueSize(w.tiles[selection])==4,"Double-click training to add two batches");
    key('B');render();click({350,411});mouse={-100,-100};photo(L"city-queue.png");
    auto& plan=w.tiles[selection];
    expect(queueSize(plan)==5&&plan.project==Farm&&queuedProject(plan,1)==Workers&&queuedProject(plan,2)==Army&&
        queuedProject(plan,3)==Army&&queuedProject(plan,4)==Fort&&w.ap==4,"Queue five buildings and batches in one city without using orders");
    key('T');render();click({391,331});photo(L"train-queue.png");
    expect(queueSize(plan)==5&&queuedProject(plan,4)==Fort,"Full queue preserves all five projects");
    for(int slot=4;slot>0;--slot){
        Pt item{263+198.f*slot,731};
        render();click(item);render();click(item);
    }
    expect(queueSize(plan)==1&&plan.project==Farm,"Cancel later projects without replacing current production");
    key(VK_ESCAPE);
    render();click({1233,735});expect(panel==Labor,"Workforce controls");
    photo(L"workforce.png");click({319,475});expect(w.tiles[selection].jobs==2&&w.ap==3,"Assign engineers");
    key('R');render();click({1115,228});render();click({286,339});
    expect(w.civ[0].research==Writing,"Redirect science");
    for(Pt p:std::vector<Pt>{{811,278},{308,393},{814,446},{814,512}}){render();click(p);}
    photo(L"study.png");expect(researchSize(w.civ[0])==5&&queuedTech(w.civ[0],4)==Computing,"Click a five-tech chain with pending prerequisites");
    click({1081,740});render();click({1081,740});expect(researchSize(w.civ[0])==4,"Undo just the final technology");key(VK_ESCAPE);
    key('D');photo(L"relations.png");key(VK_ESCAPE);
    key('V');photo(L"victories.png");key('V');render();expect(panel==Standings,"Victory opens world standings");
    photo(L"standings.png");key(VK_ESCAPE);
    key('P');photo(L"policy.png");key(VK_ESCAPE);
    key(VK_F1);photo(L"guide.png");key(VK_ESCAPE);
    int startTile=selection;
    int src=-1,dst=-1;
    for(int a:w.nearTiles(startTile))for(int b:w.nearTiles(a))if(w.tiles[b].owner<0&&w.tiles[b].terrain!=6){src=a;dst=b;}
    expect(src>=0,"Frontier exists");
    mouse=center(cam,src);photo(L"merge.png");
    expect(routeHint.find("Merge")!=string::npos,"Preview combined field attack before marching");
    click(center(cam,src),true);
    expect(w.tiles[src].army==3&&w.tiles[startTile].army==1&&fieldAttack(w,w.tiles[src])>1,"Early merge fills only two vacant slots");
    mouse={-100,-100};click(center(cam,dst),true);
    expect(w.tiles[dst].owner==-1&&w.tiles[dst].camp==0&&w.ap==3&&w.tiles[dst].army==1&&deployable(w.tiles[src])==0,"March sets up a neutral camp without buying");
    message.clear();transit={};photo(L"camp.png");
    key('L');expect(w.tiles[dst].owner==0&&w.tiles[dst].camp==-1&&w.ap==2,"Explicit purchase after arrival");
    key('M');expect(overview,"Atlas overview");key('M');
    key(VK_F5);key(VK_RETURN);
    expect(panel==ReviewMoves&&w.round==1&&remainingMoves()==8,"End turn checks soldiers and workers still ready");
    photo(L"review-moves.png");key('6');
    expect(panel==None&&detachment==Worker&&selection==startTile,"Visit the ready worker from review");
    key('S');expect(remainingMoves()==6&&w.tiles[startTile].held[Worker]==2,"Hold only the selected workers");
    key('S');expect(remainingMoves()==8,"Release a held group");
    key(VK_RETURN);key(VK_TAB);
    expect(panel==None&&readyCount(w.tiles[selection],detachment)>0,"Tab jumps from review to a ready army");
    key(VK_RETURN);key(VK_ESCAPE);expect(panel==None&&w.round==1,"Cancel turn review without advancing");
    key(VK_RETURN);key(VK_RETURN);expect(w.round==2&&w.active==0,"AI handoff");
    key(VK_F9);expect(w.round==1&&w.tiles[dst].owner==0,"Archive restore");
    message.clear();start(w,9541,1,4,2,true,1);enter();
    w.ap=0;
    int idleGroups=0;
    while(remainingMoves()&&idleGroups<12){
        key(VK_TAB);key('S');++idleGroups;
    }
    expect(!remainingMoves()&&idleGroups==10,"Cycle six single guards, capital army and workers at zero civic orders");
    key(VK_RETURN);
    expect(page==Pass&&w.active==1,"Private hotseat handoff");key(VK_RETURN);
    expect(page==Map&&selection==starts[1],"Ally capital focus");
    key(VK_RETURN);key(VK_RETURN);expect(w.round==2&&w.active==0,"Two computer opponents respond");
    key(VK_RETURN);
    expect(remainingMoves()==11,"Hotseat movement refreshes only on a new turn");
    int a=selection,b=w.nearTiles(a).front();w.tiles[b].owner=2;w.tiles[b].district=-1;w.tiles[b].army=3;
    engage(b);expect(panel==Conflict,"Tactical choices");photo(L"council.png");
    int ap=w.ap;
    commandBattle(true);
    expect(panel==Conflict&&w.ap==ap&&message.find("Withdrew")!=string::npos,"Withdraw without loss");
    commandBattle();
    expect(w.links[0][2].war&&w.links[2][0].war,"Tactical combat starts a mutual war");
    message.clear();photo(L"war.png");key('D');photo(L"war-relations.png");
    expect(panel==Foreign&&rival==2,"Relations opens at the belligerent nation");
    key(VK_ESCAPE);
    expect(panel==None&&w.ap==ap&&!deployable(w.tiles[a])&&(w.tiles[b].side()!=0||!deployable(w.tiles[b])),"3D battle spends participating moves only");
    World saved;expect(load(saved,autosave())&&saved.tiles[b].army==w.tiles[b].army&&saved.ap==w.ap,"Tactical result persisted");
    w.round+=truceDelay;w.links[0][2].opinion=w.links[2][0].opinion=-35;
    key('D');render();click({903,445});expect(w.links[0][2].war,"Angry opponent refuses an early truce");
    w.round+=warFatigue-truceDelay;message.clear();photo(L"truce.png");click({903,445});
    expect(!w.links[0][2].war&&w.links[0][2].peace==8&&w.ap==ap-1,"Make peace through Relations at any opinion after six rounds");
    key(VK_ESCAPE);
    // Exercise incoming terms, safe transit and a separate war confirmation.
    start(w,77,0,2,1,false,1);enter();
    const int port=w.home(0);
    w.tiles[port+1]={};w.tiles[port+1].owner=1;
    w.tiles[port+2]={};sight(w);
    w.links[1][0].offer=3;
    key('D');render();photo(L"passage-offer.png");
    click({827,659});expect(!w.links[1][0].offer&&!w.links[0][1].open&&w.ap==4,"Decline an offer without spending an order");
    w.links[1][0].offer=1;render();click({406,659});
    expect(w.links[1][0].open==10&&w.links[0][1].trade==10&&w.ap==3,"Counter a trade proposal with two-way passage");
    message.clear();photo(L"open-borders.png");key(VK_ESCAPE);
    key('6');engage(port+2);
    expect(selection==port+2&&transit.path.size()==3&&w.tiles[port+1].owner==1&&!w.links[0][1].war,"Cross through a partner without taking land");
    key('D');render();click({1081,662});render();click({399,672});
    expect(!confirmWar&&!w.links[0][1].war&&w.links[0][1].open==10,"Back out of a declaration without losing passage");
    render();click({1081,662});render();click({877,672});
    expect(!confirmWar&&w.links[0][1].war&&!w.links[0][1].open&&!w.links[1][0].trade&&w.ap==2,"Declare war explicitly and cancel access");
    key(VK_ESCAPE);focus(port);
    w.civ[0].tech=(1<<Writing)|(1<<Banking)|(1<<Tools)|(1<<Steel)|(1<<Engines);
    w.tiles[port].built|=buildingBit(Market)|buildingBit(Mill);
    key('B');render();click({341,344});render();click({877,278});
    expect(w.tiles[port].project==Bank&&queuedProject(w.tiles[port],1)==Factory,"Bank and Factory share the normal production queue");
    message.clear();photo(L"industry.png");key('R');
    expect(panel==Study,"Open research directly from a city queue");
    key('B');expect(panel==Industry&&selection==port,"Return to the same building queue");key(VK_ESCAPE);
    start(w,51703,0,4,1,false,1,2);enter();
    int home=w.home(0);
    expect(w.cols==47&&w.rows==31&&w.tiles[home].workers==2,"Vast founding workers");
    key('T');photo(L"train.png");click({391,331});
    expect(panel==Train&&w.tiles[home].project==Workers,"Train a worker");key(VK_ESCAPE);
    for(int q=0;q<8&&w.tiles[home].project;++q)endTurn();
    key('N');expect(detachment==Worker&&selection==home&&w.tiles[home].workers==3,"Find new workers after AI handoff");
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
    expect(pickKind(Ranger)&&pickKind(Worker),"Close-up archer and worker hit tests");
    key('Z');render();click(center(cam,home+1),true);
    expect(selection==home+1&&w.tiles[home].workers==2&&w.tiles[home+1].workers==1,"Send a worker to grain");
    expect(transit.path.size()==2&&transit.moving.workers==1&&transit.moving.army==0,"Worker follows connected route");
    transit.began-=140;photo(L"march.png");
    render();click({1175,482});expect(w.tiles[home+1].improvement==Crops,"Farm through inspector");
    message.clear();key('Z');photo(L"farm.png");key('Z');
    key('H');key('2');click(center(cam,home+1),true);
    expect(selection==home+1&&troops(w.tiles[home+1],Scout)==1&&w.tiles[home].army==2,"March only scouts");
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
    w.civ[0].tech|=(1<<Writing)|(1<<Steel)|(1<<Engines);w.civ[0].money=500;
    auto nextRound=[&]{int side=w.active;do{advance(w);}while(w.winner<0&&w.active!=side);};
    nextRound();key('H');order(Rally,home,0);
    w.tiles[home].built|=buildingBit(Barracks)|buildingBit(Garrison);
    key('B');render();click({908,480});key(VK_ESCAPE);
    expect(w.tiles[home].project==WarCollege&&armyLimit(w,0)==3,"Military academy selected from city buildings");
    order(Rush,home,0);expect(armyLimit(w,0)==12,"Officers unlock formations with known tech");
    for(int k:{Guns,Tanks}){order(Build,home,k);order(Rush,home,0);}
    message.clear();key('Z');photo(L"all-units.png");
    expect(pickKind(Gun)&&pickKind(Tank),"Artillery and tanks selectable after training");
    key(VK_F5);key(VK_F9);key('N');
    expect(w.cols==47&&detachment==Tank&&w.tiles[home+1].improvement==Crops,"Vast reload restores units, arrivals and worker projects");
    key('M');for(auto& t:w.tiles)t.seen|=17;
    mouse={-100,-100};photo(L"world.png");
    // Exercise the actual map dispatcher, inspector and confirmation buttons.
    start(w,51703,0,4,1,false,1,2);enter();
    auto& base=w.tiles[home];
    w.civ[0].officers=true;w.civ[0].tech|=(1<<Writing)|(1<<Steel);
    base.army=8;
    int dest=home+4;
    for(int k=2;k<=9;++k){
        auto& tile=w.tiles[home+k];tile={};tile.owner=0;tile.seen=17;
    }
    w.tiles[dest].pop=2;w.tiles[dest].name=4;
    key('W');engage(home+1);
    render();click({1180,482});
    render();click({1353,530});
    expect(w.tiles[home+1].improvement==Crops&&w.tiles[home+1].road(),"Add a road to an existing farm");
    engage(dest,true);
    expect(selection==home+1&&w.tiles[dest].workers==0,"Worker cannot pave a second march after moving");
    nextRound();
    int money=w.civ[0].money;
    engage(dest,true);
    expect(selection==dest&&transit.path.size()==4&&w.tiles[dest].workers==1&&w.civ[0].money==money-16,"Shift paves only missing road sections");
    w.ap=4;key('H');key('0');
    engage(dest,false,true);
    expect(base.army==1&&w.tiles[dest].army==7,"Ctrl leaves one guard");
    key('H');engage(home+1);
    expect(!base.army&&base.owner==0,"Last soldier leaves a city exposed");
    focus(home+2);mouse={-100,-100};message.clear();transit={};photo(L"roads.png");
    focus(home+1);key('Z');photo(L"road-farm.png");key('Z');
    nextRound();focus(dest);key('0');engage(home,true);
    expect(base.army==1&&w.tiles[dest].army==6,"Shift marches one soldier");
    key('H');engage(home+9);
    expect(selection==home,"A reinforcement cannot immediately march again");
    nextRound();engage(home+9);
    expect(selection==home+6&&w.ap==actionCount(w,0)&&transit.path.size()==7,"Distant click follows linked road for first leg");
    w.ap=4;focus(dest);
    w.civ[0].culture=10;
    int site=dest+Cols;w.tiles[site]={};w.tiles[site].seen=17;
    engage(site,true);
    expect(selection==site&&w.tiles[site].camp==0&&w.tiles[site].army==1,"Detach one soldier on neutral land");
    key('I');expect(w.tiles[site].owner==0&&!w.civ[0].culture,"Acquire land through culture");
    focus(dest);w.ap=4;
    auto& field=w.tiles[dest+1];field.owner=1;field.workers=1;
    w.links[0][1].trade=w.links[1][0].trade=5;
    engage(dest+1,false,true);message.clear();
    expect(panel==Conflict&&attackOrder==AssaultReserve&&field.owner==1,"Review unguarded territory before occupation");
    photo(L"occupation.png");key(VK_ESCAPE);
    expect(field.owner==1&&w.ap==4&&w.links[0][1].trade==5,"Cancel an attack without changing a treaty");
    engage(dest+1,false,true);render();click({375,445});
    expect(field.owner==0&&field.army==4&&field.workers==1&&w.tiles[dest].army==1&&w.ap==4&&w.links[0][1].opinion==-22&&!w.links[0][1].trade,"Occupy with no combat and show diplomatic cost");
    // Six residents and six incoming troops form a full army.
    start(w,51703,0,4,1,false,1,2);enter();
    w.civ[0].officers=true;w.civ[0].tech|=(1<<Writing)|(1<<Steel)|(1<<Engines);
    int stack=home+2;
    auto& army=w.tiles[stack];army={};army.owner=0;army.army=6;army.seen=17;
    for(int j:{1,2,3,4,Cols+2,Cols+3}){
        auto& tile=w.tiles[stack+j];tile={};tile.owner=0;tile.army=1;tile.seen=17;
    }
    w.tiles[stack+3].workers=1;
    w.ap=0;
    focus(stack+2);zoom(.73f,center(cam,stack+2));render();click(center(cam,stack));key('0');
    photo(L"gather-start.png");click({75,418});
    expect(gathering&&selection==stack,"Arm Gather from the map toolbar");
    auto left=center(cam,stack+1),right=center(cam,stack+4);
    Pt from{left.x-54,left.y-57},to{right.x+55,right.y+164};
    pointer(WM_LBUTTONDOWN,from);pointer(WM_MOUSEMOVE,to);key(VK_ESCAPE);pointer(WM_LBUTTONUP,to);
    expect(!gathering&&!w.ap&&army.army==6,"Cancel a box without moving a single guard");
    key('G');pointer(WM_LBUTTONDOWN,from);pointer(WM_MOUSEMOVE,to);photo(L"gather.png");
    expect(drag==4&&army.army==6&&routeHint.find("6 + 6 = 12")!=string::npos,"Preview all six reinforcements without changing the map");
    pointer(WM_LBUTTONUP,to);
    expect(!gathering&&army.army==12&&hasGeneral(w,army)&&!w.ap&&readyCount(army)==6&&w.tiles[stack+3].workers==1,"Full formation gains a general and keeps six defenders ready");
    for(int j:{1,2,3,4,Cols+2,Cols+3})if(w.tiles[stack+j].owner!=0||w.tiles[stack+j].army)throw std::runtime_error("Gather changed land");
    photo(L"gather-result.png");
    key('U');mouse={-100,-100};message.clear();photo(L"ready-roster.png");key('W');
    expect(panel==None&&detachment==Worker&&readyCount(w.tiles[selection],Worker),"Worker shortcut from roster selects a ready worker");
    focus(stack);
    engage(stack+1);
    expect(army.army==6&&!hasGeneral(w,army)&&w.tiles[stack+1].army==6&&!deployable(w.tiles[stack+1]),"Splitting the general’s formation moves only the original six");
    start(w,51703,0,2,1,false,1);enter();
    int seat=selection;
    auto& hub=w.tiles[seat];
    key('1');key('K');expect(!readyCount(hub,Infantry)&&hub.fortified==1,"Fortified infantry wait without reminders");
    key(VK_RETURN);expect(panel==ReviewMoves&&selection==seat&&detachment==Scout&&cam.r>=105,"Review zooms past fortified infantry to the next unit");
    key(VK_ESCAPE);key('Q');expect(!deployable(hub,Scout)&&w.ap==4,"Recon spends only the selected scouts");
    key('K');key('K');key('1');key('K');
    expect(readyCount(hub,Infantry)>0,"Release infantry for new orders");
    order(Build,seat,Farm);key('6');key('F');render();click({739,405});
    expect(panel==Works&&hub.works==3&&buildsLeft(hub)==5,"Assist a building from the works panel");
    render();click({1104,302});expect(hub.autoWorkers&&worksForecast.size()==5,"Auto previews the remaining five builds");
    photo(L"city-works.png");key(VK_ESCAPE);key(VK_RETURN);
    expect(panel==ReviewMoves&&worksForecast.size()==5,"Review forecasts charges before committing");
    int improved=0;for(int hex:w.nearTiles(seat))improved+=w.tiles[hex].improvement!=NoWork;
    key(VK_RETURN);
    for(int hex:w.nearTiles(seat))improved-=w.tiles[hex].improvement!=NoWork;
    expect(improved==-5&&w.active==0,"Automatic workers carry out the preview");
#include "command_verify.inl"
#include "world_verify.inl"
#include "trade_verify.inl"
#include "siege_verify.inl"
    start(w,51703,0,2,1,false,1);enter();
    w.civ[0].money=350;
    key('T');render();click({395,503});key(VK_ESCAPE);order(Rush,seat,0);
    expect(w.tiles[seat].settlers==1&&detachment==Settler,"Train a settler from the available units");
    for(int j=2;j<=3;++j){w.tiles[seat+j]={};w.tiles[seat+j].seen=17;}
    w.tiles[seat+3].terrain=2;
    photo(L"settler.png");engage(seat+3);
    expect(w.tiles[seat+3].camp==0&&w.tiles[seat+3].owner<0,"Move a settler over unowned ground without annexing it");
    key('L');message.clear();photo(L"founding.png");render();click({1255,622});
    expect(towns(w,0)==2&&!w.tiles[seat+3].settlers,"Buy and found a second city with one settler");
    focus(seat+2);key('L');focus(seat);w.tiles[seat].food=8;
    key('F');render();click({936,235});photo(L"food-aid.png");click({1120,399});
    expect(w.tiles[seat].food==3&&w.tiles[seat+3].food==5,"Transfer exactly five food to the connected town");
    key(VK_ESCAPE);
    w.tiles[seat+1].improvement=w.tiles[seat+2].improvement=Road;
    w.tiles[seat+3].project=Fort;
    key('F');render();click({936,235});message.clear();photo(L"road-aid.png");
    expect(roadPlan(w,0)[seat+3].work>0&&worksPage==1,"Connected cities display automatic road deliveries in Supplies");
    key(VK_ESCAPE);
    w.tiles[seat+4]={};w.tiles[seat+4].terrain=6;w.tiles[seat+4].seen=17;
    expect(w.tiles[seat+3].workers==2&&w.tiles[seat+3].army==3&&positionDefense(w,w.tiles[seat+3])==16,"Highland city has a workforce, defenders and home pride");
    w.ap=1;
    focus(seat+4);key('L');render();click({1251,487});message.clear();
    expect(w.tiles[seat+4].improvement==Fishery&&w.tiles[seat+4].district==seat+3&&!w.civ[0].knows(Sailing),"Build a fishery before Navigation from a shore worker");
    w.tiles[seat+1].resource=1;
    key('C');render();click({694,735});
    expect(panel==None&&w.tiles[selection].resource==1&&visible(w,0,selection),"Find a visible grain source through Cities");
    focus(seat);w.tiles[seat].veteran=2;
    render();click({1376,327});expect(panel==Promotions,"Army badge opens veteran training");
    photo(L"veterans.png");click({1023,558});
    expect(w.tiles[seat].traits==Medics&&panel==Promotions,"Choose field medics and keep a second choice");
    render();click({355,558});key(VK_ESCAPE);key('E');
    expect(panel==Promotions&&w.tiles[seat].traits==(Medics|Vanguard)&&!choicesLeft(w.tiles[seat]),"Reopen trained army with E");
    w.tiles[seat].veteran=3;
    render();click({685,558});render();
    expect(w.tiles[seat].traits==(Medics|Vanguard|Bulwark)&&!choicesLeft(w.tiles[seat]),"Third rank unlocks the last selectable trait");
    photo(L"veterans-complete.png");
    w.tiles[seat].veteran=7;render();
    expect(!choicesLeft(w.tiles[seat])&&veteranPercent(7)==38&&veteranAttack(7)==1&&veteranDefense(7)==1,"Rank seven has both early milestones and no extra trait choices");
    photo(L"veterans-milestones.png");
    w.tiles[seat].veteran=maxVeteranRank;render();
    expect(panel==Promotions&&maxVeteranRank==10&&!choicesLeft(w.tiles[seat])&&veteranPercent(10)==44&&veteranAttack(10)==2&&veteranDefense(10)==2,"Rank ten awards the final attack and defense bonuses");
    photo(L"veterans-maximum.png");
    key(VK_ESCAPE);
    start(w,51703,0,2,1,false,1);enter();
    const int capitalHex=selection;
    key('2');key('2');expect(detachment==Scout,"Reselecting scouts keeps the rest of the garrison home");
    render();click({959,870});mouse={-100,-100};message.clear();
    const int expedition=selection;
    expect(expedition!=capitalHex&&w.tiles[capitalHex].army==2&&w.tiles[expedition].exploring==(1<<Scout)&&
           w.tiles[expedition].moved[Scout]==1&&w.ap==4,"Auto explore button sends only scouts and preserves orders");
    photo(L"exploring.png");
    key(VK_F5);key('X');
    expect(!w.tiles[expedition].exploring,"Stop exploring with X");
    key(VK_F9);focus(expedition);
    expect(w.tiles[expedition].exploring==(1<<Scout),"Exploration restored from the archive");
    key('K');expect(!w.tiles[expedition].exploring&&w.tiles[expedition].fortified,"Fortification replaces exploration");
    focus(capitalHex+1);mouse=center(cam,capitalHex-1);message.clear();
    photo(L"provisions.png");
    render();click({1237,670});
    expect(gathering&&w.tiles[selection].army==1,"Field reinforcements open Gather without creating troops");key(VK_ESCAPE);
    for(int j:w.nearTiles(capitalHex))if(w.tiles[j].terrain==2){focus(j);break;}
    mouse=center(cam,capitalHex+1);message.clear();
    expect(ground(w.tiles[selection]).sight==1&&positionDefense(w,w.tiles[selection])==8,"Highland sentry gains sight, defense and home pride");
    photo(L"highland.png");
    key(VK_F1);render();click({320,574});photo(L"terrain-guide.png");key(VK_ESCAPE);
    // An exposed field cannot spend emergency militia money, even via the keyboard.
    w.active=1;w.tiles[selection].army=0;threat.from=w.home(1);threat.to=selection;panel=Incoming;
    int before=w.civ[0].money;
    key('B');expect(panel==Incoming&&!w.tiles[selection].army&&w.civ[0].money==before,"No emergency militia outside cities");
    panel=None;
    // Make the interruption independent of which victory the AI campaign pursues.
    start(w,921,0,2,1,false,1);w.round=25;
    auto& challenger=w.civ[1];challenger.focus=Domination;challenger.officers=true;
    challenger.tech=(1<<Writing)|(1<<Tools)|(1<<Steel);
    int post=w.home(1)+1;
    auto& outpost=w.tiles[post];outpost.owner=0;outpost.district=-1;outpost.pop=2;outpost.army=1;outpost.terrain=0;
    w.tiles[w.home(1)].army=armyLimit(w,1);
    enter();endTurn();
    expect(panel==Incoming&&selection==post&&w.tiles[selection].side()==w.first&&cam.r==120,"Paused before combat at the threatened human tile");
    photo(L"incoming.png");
    int budget=w.civ[0].money;
    key('Y');expect(panel==Incoming&&yieldTo<0,"Yield empty land cannot bypass a defended city");
    key('B');
    expect(w.civ[0].money==budget-10,"Brace spends exactly ten credits");
    int interruptions=0;
    while(panel==Incoming&&interruptions++<100)key('D');
    expect(panel!=Incoming&&w.active==w.first,"Incoming attacks pause, focus and resume");
    start(w,921,0,2,1,false,1);w.round=25;
    w.civ[1].focus=Domination;w.civ[1].officers=true;
    w.civ[1].tech=(1<<Writing)|(1<<Tools)|(1<<Steel);
    w.tiles[w.home(1)].army=armyLimit(w,1);
    auto& empty=w.tiles[post];empty={};empty.owner=0;empty.terrain=0;
    enter();endTurn();
    expect(panel==Incoming&&threat.to==post&&emptyField(empty),"Empty land still pauses before the first occupation");
    w.civ[0].money=485;w.civ[0].ore=506;
    saved=w;const auto pendingThreat=threat;
    photo(L"yield.png");key('D');
    expect(empty.owner==1&&w.civ[0].money==485&&w.civ[0].ore==506&&yieldTo<0,"Yield one tile without paying credits or ore");
    w=saved;threat=pendingThreat;panel=Incoming;selection=post;defenseResult.clear();
    key('Y');
    expect(yieldTo==1&&empty.owner==1&&w.active==0&&w.civ[0].money==485&&w.civ[0].ore==506,"Yield empty land resolves for free and resumes");
    endTurn();expect(yieldTo<0,"Yield order expires on the next handoff");
    start(w,51703,0,4,1,false,1,1);enter();
    int yard=w.home(0);
    key('T');render();click({850,320});key(VK_ESCAPE);
    key('2');key('X');int recon=selection;
    key(VK_RETURN);
    expect(panel==ReviewMoves&&guardReady(false)==8&&remainingMoves()==10,"Review excludes an explorer from eight guard candidates");
    key('G');
    expect(panel==ReviewMoves&&remainingMoves()==2&&!guardReady(false)&&detachment==Worker&&
        w.tiles[recon].exploring==(1<<Scout)&&w.tiles[yard].fortified==((1<<Infantry)|(1<<Ranger)),"Guard leaves the worker and explorer alone");
    key('C');
    expect(panel==Cities&&cityAttention(w)==1&&deploymentShortfall(w,yard)==1,"Cities warns about a batch before training finishes");
    w.tiles[yard].works=workCost(w,Army);
    photo(L"city-alert.png");click({1126,314});
    expect(panel==Train&&selection==yard&&deploymentReady(w,yard),"City warning opens the affected training queue");
    photo(L"blocked-batch.png");key(VK_ESCAPE);render();click({1181,638});
    expect(detachment==-1&&message.find("Move 1 troop out")!=string::npos,"Make room explains how to free a slot");
    w.links[0][3].peace=w.links[3][0].peace=1;
    w.links[0][3].opinion=w.links[3][0].opinion=-23;
    key('D');expect(panel==Foreign&&rival==3,"Relations finds an expiring pact before the next handoff");
    photo(L"pact-ending.png");key(VK_ESCAPE);
    w.civ[1].stage=2;key('V');
    expect(panel==Goals&&raceAlert(w,0).side==1,"A rival lunar base appears in the victory race");
    photo(L"race.png");key(VK_ESCAPE);
    {
        const auto snapshot=w;
        w.civ[1].stage=3;w.civ[1].voyage=4;
        key('V');key('V');photo(L"voyage.png");key(VK_ESCAPE);
        w.round=Limit;w.winner=w.players;w.ending=Draw;enter();
        expect(page==Finished,"A time limit draw reaches the results without choosing a nation");
        photo(L"draw.png");
        w=snapshot;enter();
    }
    for(int j=0;j<16;++j)notify(w,0,"Report "+num(j));
    key('J');render();click({1112,745});
    expect(panel==Archives&&journalPage==1,"Older campaign reports are reachable");
    key(VK_ESCAPE);
    start(w,15483,2,4,1,false,1);enter();
    for(int i=0;i<Limit&&page==Map;++i){
        computer(w);if(w.winner>=0){enter();break;}endTurn();
        while(panel==Incoming&&interruptions++<2000)key('D');
        if(panel==Incoming)break;
    }
    expect(page==Finished&&w.winner>=0,"Campaign reaches end screen");photo(L"finish.png");
    saveTurn();key(VK_RETURN);expect(page==Home,"Returned to title");
    open(false);expect(page==Finished&&w.seed==15483,"Reopen the campaign result");
    key('R');expect(page==Setup&&climate==2&&players==4&&skill==1&&w.winner<0,"New world retains settings without the old map");
    key(VK_RETURN);expect(panel==Overwrite,"Replay confirms before replacing an autosave");
    report<<"Empires 1.18.0 verification complete"<<std::endl;return 0;
}
static LRESULT CALLBACK process(HWND hwnd,UINT msg,WPARAM key,LPARAM data){
    auto* app=reinterpret_cast<Client*>(GetWindowLongPtr(hwnd,GWLP_USERDATA));
    if(!app)return DefWindowProc(hwnd,msg,key,data);
    auto& a=*app;
    auto point=[&](long x,long y)->Pt{return {(x-a.dx)/a.scale,(y-a.dy)/a.scale};};
    auto move=[&]{a.mouse=point(GET_X_LPARAM(data),GET_Y_LPARAM(data));};
    switch(msg){
    case WM_CLOSE:
        if(a.panel!=Incoming&&(a.page==Map||a.page==Pass)&&!save(a.w,a.autosave())&&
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
        // On Windows the second press in a quick pair replaces WM_LBUTTONDOWN.
        if(a.panel==Industry||a.panel==Train||a.panel==Operations)return SendMessage(hwnd,WM_LBUTTONDOWN,key,data);
        move();
        if(a.gathering)break;
        if(a.page==Map&&a.panel==None&&a.mouse.y>=80&&a.mouse.y<817&&a.mouse.x<(a.hidden?1440:1098)
           &&pick(a.cam,a.mouse.x,a.mouse.y)==a.selection)a.detail();
        break;
    }
    case WM_LBUTTONDOWN:case WM_RBUTTONDOWN:case WM_MBUTTONDOWN:
        move();a.wheelTarget=0;
        if(a.gathering){
            if(msg!=WM_LBUTTONDOWN||a.mouse.x<0||a.mouse.x>=(a.hidden?1440:1098)||a.mouse.y<80||a.mouse.y>=817){
                a.gathering=false;a.drag=0;ReleaseCapture();break;
            }
            a.drag=4;
        }else a.drag=msg==WM_LBUTTONDOWN?1:msg==WM_RBUTTONDOWN?2:3;
        a.down=a.last=a.mouse;a.moved=false;SetCapture(hwnd);break;
    case WM_MOUSEMOVE:
        move();
        if(a.drag&&a.drag!=4&&a.page==Map&&a.panel==None){
            if(std::hypot(a.mouse.x-a.down.x,a.mouse.y-a.down.y)>5)a.moved=true;
            if(a.moved){a.cam.x+=a.mouse.x-a.last.x;a.cam.y+=a.mouse.y-a.last.y;a.adjust();}
            a.last=a.mouse;
        }break;
    case WM_CAPTURECHANGED:if(a.drag==4)a.gathering=false;a.drag=0;return 0;
    case WM_KILLFOCUS:if(a.gathering){a.gathering=false;a.drag=0;ReleaseCapture();}break;
    case WM_LBUTTONUP:case WM_RBUTTONUP:case WM_MBUTTONUP:{
        if(a.drag==4&&msg!=WM_LBUTTONUP)break;
        move();int old=a.drag;a.drag=0;ReleaseCapture();
        if(old==4){if(a.gathering)a.finishGather();break;}
        if(old&&!a.moved&&old!=3){a.render();a.click(a.mouse,old==2);}
        break;
    }
    case WM_MOUSEWHEEL:if(!a.gathering&&a.page==Map&&a.panel==None){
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
        a.hwnd=CreateWindow(wc.lpszClassName,L"Abner Empires   /   1.18.0",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,width,height,nullptr,nullptr,instance,nullptr);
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
