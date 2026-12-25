#include "atlas.h"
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
enum Panel { None, Guide, Industry, Study, Foreign, Domestic, Goals, Archives, Conflict, Pause, Cities, Workers, Overwrite };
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
    Pt mouse{-100,-100},down{},last{};
    int drag=0;bool moved=false,testing=false,hidden=false,overview=false,haveSave=false;
    World w;
    int selection=-1,target=-1,rival=1,guide=0,climate=0,players=4,humans=1,skill=1,seed=51703,founder=0;
    bool teams=false;
    Page page=Home;Panel panel=None;
    string message;ULONGLONG expires=0;
    std::ofstream report;
    void toast(string text){message=std::move(text);expires=GetTickCount64()+4400;}
    ~Client(){
        releaseAtlas();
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
        haveSave=fs::exists(autosave());
        if(testing)report.open(folder/"report.txt");
        else seed=10000+int(GetTickCount64()%90000);
        preview();
    }
    std::wstring autosave()const{return (folder/L"campaign.sav").wstring();}
    std::wstring manual()const{return (folder/L"archive.sav").wstring();}
    void preview(){start(w,seed,climate,players,humans,teams,skill);founder%=players;w.active=w.first=founder;}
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
        if(rt->EndDraw()==D2DERR_RECREATE_TARGET){releaseAtlas();window.Reset();brush.Reset();}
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
        auto why=check(w,a,i,j);
        Fn fn;
        if(why.empty())fn=[=]{order(a,i,j);};
        button(r,label,fn,fn?kind:0,fn?tip:why,15);
    }
    void paint();
    void mainMenu();
    void board();
    void inspector();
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
constexpr const char* aims[]={"Take the last city of every opposing nation.","Hold 3 cities and bank 2,100 credits.","Discover Stellar physics and run 4 academies.",
    "Accumulate 1,300 culture.","Earn 100 favor. Hold trade and peace with 2 rivals or all survivors.","Launch a station, found a lunar base, then finish a colony ship."};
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
    Camera c=setup?Camera{605,202,23.5f}:Camera{165+15*sinf(time*.062f),-33,54};
    if(setup)c={587,206,24.4f};
    if(!setup){
        drawAtlas(rt,fonts.Get(),w,c,-1,-1,-1,time);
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
        button({271,y+71,176,47},"Load archive",fs::exists(manual())?Fn([&]{open(true);}):Fn{});
        button({82,780,122,41},"Exit",[&]{PostQuitMessage(0);});
        text(230,800,291,"WINDOWS   /   v1.0.0",14,muted,3);
        text(1060,831,310,"ATLAS    /    "+num(seed),15,paper,3,2);
        return;
    }
    box({0,0,1440,900},bg);
    motif(84,79,30,gold);text(142,78,715,"Found a civilization",41,paper,2);
    button({1228,55,148,44},"Back    Esc",[&]{page=Home;});
    line(64,141,1376,141);box({64,177,449,538},navy);
    float y=230;
    auto row=[&](string label,string value,Fn fn){
        text(90,y,162,label,17,muted,1);button({254,y-24,229,49},value+"     >",std::move(fn));
        y+=69;
    };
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
    drawAtlas(rt,fonts.Get(),w,c,-1,-1,-1,time);rt->PopAxisAlignedClip();
    border({552,177,823,496});
    text(552,701,827,"19 × 13 HEXES     /     120 ROUNDS     /     SIX VICTORY PATHS",15,muted,3);
    text(65,763,832,teams?"Tideborn and Verdant face Dominion and Meridian. Partners share sight and victory. Each nation manages its own treasury.":"Each nation has its own treasury and victory goals. In hotseat games, pass the PC between players after each turn.",18,muted,0,0,89);
    button({994,766,381,67},"Begin campaign    Enter",[&]{if(haveSave)show(Overwrite);else{preview();enter();saveTurn();}},1,"",19);
}
void Client::adjust(){
    float right=hidden?1440.f:1098.f;
    float ww=33.78f*cam.r,hh=20*cam.r;
    cam.x=ww<right?(right-ww)/2+cam.r:clamp(cam.x,right-ww+cam.r,cam.r);
    cam.y=hh<730?452-hh/2+cam.r:clamp(cam.y,815-hh+cam.r,90+cam.r);
}
void Client::focus(int i){
    if(i<0)return;
    selection=i;overview=false;target=-1;
    cam={0,0,max(56.f,cam.r)};auto p=center(cam,i);
    cam.x=(hidden?720:570)-p.x;cam.y=429-p.y;adjust();
}
void Client::zoom(float f,Pt p){
    float rr=clamp(cam.r*f,31.f,108.f);
    cam.x=p.x+(cam.x-p.x)*rr/cam.r;cam.y=p.y+(cam.y-p.y)*rr/cam.r;
    cam.r=rr;overview=false;adjust();
}
void Client::mapToggle(){
    if(overview){cam.r=65;focus(selection);return;}
    overview=true;cam={0,0,hidden?36.f:31.6f};adjust();
}
void Client::board(){
    int s=w.active;auto& c=w.civ[s];auto y=income(w,s);
    int hovered=pick(cam,mouse.x,mouse.y);
    float width=hidden?1440.f:1098.f;
    rt->PushAxisAlignedClip({0,80,width,817},D2D1_ANTIALIAS_MODE_ALIASED);
    drawAtlas(rt,fonts.Get(),w,cam,s,selection,panel==None?hovered:-1,time);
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
    stat("CREDITS",num(c.money)+"  "+sign(y.money),gold,"Net each turn after upkeep. Six troops cost one credit per turn.");
    stat("ORE",num(c.ore)+"  "+sign(y.ore),paper,"Iron, foundries and highland cities supply construction and military stock.");
    stat("SCIENCE",sign(y.science),0x99dffc,"Research per turn across your cities. Open Research to change your goal.");
    stat("CULTURE",num(c.culture)+"  "+sign(y.culture),0xd5a9fd,"Spend culture on border influence or keep 1,300 to win.");
    stat("FAVOR",num(c.favor),mint,"Send aid and combine trade with peace to gain favor.");
    stat("ORDERS",num(w.ap)+" / "+num(actionCount(w,s)),w.ap?mint:red,"Each map or council action uses an order. Projects and research are free to assign.");
    button({1099,18,133,43},"Guide    ?",[&]{show(Guide);});
    button({1245,18,172,43},"Menu    Esc",[&]{show(Pause);});
    if(!hidden){
        box({1098,81,342,736},navy);line(1098,80,1098,817);
        inspector();
        const char* labels[]={"Cities     C","Research  R","Relations  D","Policies    P","Victory    V"};
        const Panel dest[]={Cities,Study,Foreign,Domestic,Goals};
        for(int k=0;k<5;++k){
            auto item=dest[k];button({18,100+49.f*k,130,42},labels[k],[=]{show(item);},0,"",15);
        }
        if(c.research>=0){
            auto& tech=techs[c.research];
            int eta=max(1,(tech.cost-c.studied+y.science-1)/max(y.science,1));
            box({18,730,254,66},bg,.95f);border({18,730,254,66});
            text(32,754,157,tech.name,16,paper,1);
            text(188,754,69,num(eta)+" turns",14,mint,1,2);
            meter(32,775,224,c.studied,tech.cost,mint);
            hits.push_back({{18,730,254,66},[&]{show(Study);},"Change research. Progress carries over."});
        }
        if(hovered>=0&&hovered<N&&mouse.x>276&&mouse.x<width&&mouse.y>80&&mouse.y<817&&panel==None){
            auto& t=w.tiles[hovered];
            if(t.seen&(1<<s)){
                string info=terrainNames[t.terrain];
                if(t.resource)info+="  /  "+string(resourceNames[t.resource]);
                if(visible(w,s,hovered)){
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
    text(380,872,727,"Right-click to order     /     Drag to pan     /     Scroll to zoom     /     H for capital",15,muted);
    hits.push_back({{367,821,738,77},[&]{show(Archives);},"Open campaign journal"});
    button({1120,832,297,55},"End turn     Enter",[&]{endTurn();},1,"Build projects and science progress at the end of your turn.",18);
}
void Client::inspector(){
    int i=selection,s=w.active;
    if(i<0||i>=N)return;
    auto& t=w.tiles[i];constexpr float l=1120;
    bool current=visible(w,s,i),owned=t.owner==s;
    auto label=current&&t.owner>=0?nations[t.owner]:current?(t.pop||t.army?"Independent":"Unclaimed"):"Unobserved";
    text(l,113,294,string(label)+"    /    HEX "+num(i+1),14,current&&t.owner>=0?colors[t.owner]:muted,1);
    text(l,158,294,current&&t.pop?cityName(t):terrainNames[t.terrain],32,paper,2);
    string tag=terrainNames[t.terrain];
    if(t.resource)tag+="  /  "+string(resourceNames[t.resource]);
    if(current&&(t.resource==2||t.resource==4)&&!t.disaster)tag+="   "+num(42-t.mined)+" left";
    if(current&&t.disaster)tag+="   /   Crisis "+num(t.disaster);
    text(l,198,297,tag,16,t.disaster&&current?red:muted);
    line(l,225,1417,225);
    if(current){
        text(l,255,153,num(t.army)+" troops",20,paper,1);
        text(l+145,255,149,"Veterancy "+num(t.veteran),15,gold,1,2);
        if(t.influence)text(l,283,296,"Border pressure    "+num(t.influence),14,red,1);
    }
    if(!owned){
        text(l,317,292,current?"Select one of your garrisons. Right-click here to claim new land or challenge a rival.":"This area is outside your sight. Survey it to reveal troops and new territory.",17,muted,0,0,137);
        action({l,470,294,44},"Survey area    8 cr",Survey,i);
        button({l,530,294,44},"Return to capital    H",[&]{focus(capital(w,w.active));});
        return;
    }
    auto y=output(w,i);
    if(!t.pop){
        text(l,328,292,"Frontier",24,paper,2);
        text(l,363,289,"Move troops to an owned hex or claim adjacent land. Settle at least 3 hexes from another city.",17,muted,0,0,115);
        action({l,485,294,46},"Found city    45 cr   /   5 ore",Settle,i,0,1);
        action({l,541,294,44},"Fortify    +2 troops    14 cr   /   2 ore",Fortify,i);
        action({l,595,294,44},"Rally nearby troops",Rally,i,0,0,"Pull all but one troop from each neighboring friendly hex.");
        action({l,649,294,44},"Survey area    8 cr",Survey,i);
    }else{
        text(l,310,177,"Population   "+num(t.pop)+" / "+num(capacity(t)),16,paper,1);
        text(l+162,310,132,"Loyalty   "+num(t.loyalty),16,t.loyalty<35?red:mint,1,2);
        meter(l,332,294,t.food,growth(t),mint);
        text(l,355,294,"Food   "+num(t.food)+" / "+num(growth(t))+"   ("+sign(y.food)+")",15,muted,1);
        text(l,398,170,"Production   "+num(y.work),16,paper,1);
        text(l+150,398,144,"Science   "+num(y.science),16,paper,1,2);
        line(l,424,1416,424);
        string job=t.project?projects[t.project].name:"Choose a project";
        int turns=t.project?(projects[t.project].cost-t.works+y.work-1)/max(1,y.work):0;
        text(l,452,186,job,18,paper,1);
        text(l+179,452,115,t.damage?"Damaged  "+num(t.damage):t.project?num(turns)+" turns":t.governor?"Governor":"Idle",15,t.damage?red:gold,1,2);
        meter(l,476,294,t.works,projects[t.project].cost);
        button({l,502,176,44},t.project?"Change    B":"Produce    B",[&]{show(Industry);},t.project?0:1);
        if(t.damage)action({1305,502,109,44},"Repair 12",Repair,i);
        else action({1305,502,109,44},t.project?"Rush "+num(price(t)):"Rush",Rush,i,0,0,"Finish immediately with credits.");
        action({l,559,294,45},"Muster   +"+num(recruit(w,s))+" troops   /   24 cr   3 ore",Muster,i);
        action({l,614,141,42},"Festival   16 cr",Festival,i,0,0,"Restore 25 loyalty.");
        action({1271,614,143,42},"Rally troops",Rally,i,0,0,"Collect adjacent reserves here.");
        action({l,667,294,40},"Survey nearby land    8 cr",Survey,i);
    }
    if(t.pop){
        button({l,730,294,48},"Workforce    /    "+string(jobs[t.jobs]),[&]{show(Workers);});
        return;
    }
    line(l,730,1416,730);
    text(l,751,294,"Right-click a hex to move, expand or fight. Each order costs one action.",15,muted,0,0,58);
}
void Client::popup(){
    hits.clear();
    box({0,0,1440,900},0x020c13,.76f);
    box({188,93,1064,714},bg);border({188,93,1064,714});box({188,93,1064,3},gold);
    constexpr const char* titles[]={"","Field guide","City production","Research","Foreign relations","Domestic policy","Paths to victory","Campaign journal","Battle council","Campaign","Your cities","City workforce","Replace campaign?"};
    text(229,154,793,titles[panel],34,paper,2);
    button({1084,131,129,42},"Back   Esc",[&]{panel=None;});
    line(228,201,1212,201);
    int s=w.active;
    switch(panel){
    case Industry:projectsPanel();break;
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
            float x=230+497.f*(n%2),y=269+42.f*(n/2);
            if(n<24)button({x,y,480,35},cityName(t)+"    /    Pop "+num(t.pop)+"    /    "+projects[t.project].name+
                (t.damage?"    /    Damaged":""),[=]{focus(i);panel=None;},t.project?0:2);
            ++n;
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
    case Workers:{
        auto& town=w.tiles[selection];
        int people=1+town.pop/4;
        auto q=num(people),b=num(2*people);
        string effects[]={"Standard food, work and income","+"+b+" food, -"+q+" work","+"+b+" work, -"+q+" food",
            "+"+b+" science, -"+q+" income","+"+b+" culture, -"+q+" income"};
        text(230,245,975,cityName(town)+"    /    "+num(town.pop)+" population    /    Spend one order to reassign workers.",19,muted);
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
        button({230,446,454,55},"Load manual archive    F9",fs::exists(manual())?Fn([&]{open(true);}):Fn{});
        button({230,517,454,55},"Campaign journal    J",[&]{show(Archives);});
        button({230,588,454,55},"Save and return to title",[&]{if(save(w,autosave())){haveSave=true;page=Home;panel=None;preview();}else toast("Save failed. Campaign still open.");});
        button({230,659,454,55},"Save and exit",[&]{SendMessage(hwnd,WM_CLOSE,0,0);});
        text(737,328,431,"A record of your reign",23,gold,2);
        text(737,373,424,"Empires autosaves after each handoff. A manual archive is separate and stays until you replace it. Loading an archive returns to that turn.",18,muted,0,0,166);
        text(737,598,424,"Local play    /    Abner Empires 1.0.0",16,mint,1);break;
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
    for(int i=1;i<Projects;++i){
        float x=229.f+499*((i-1)%2),y=261.f+73*((i-1)/2);
        auto& p=projects[i];Rect r{x,y,482,65};
        string why=check(w,Build,selection,i);
        bool active=t.project==i;
        bool able=why.empty()&&!active;
        box(r,active?0x154940:r.has(mouse)?slate:navy);
        if(able||active)box({x,y,3,65},active?mint:gold);
        text(x+17,y+19,218,p.name,17,able||active?paper:muted,1);
        text(x+212,y+19,255,active?"In production":t.has(i)?"Built":able?num(p.cost)+" work":why,14,active?mint:able?gold:muted,1,2);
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
        string eta=num(max(1,(item.cost-c.studied+rate-1)/rate))+" turns";
        text(x+196,y+19,269,known?"Discovered":active?"Active    /    "+eta:why.empty()?eta:why,14,active||known?mint:why.empty()?gold:muted,1,2);
        text(x+17,y+44,454,item.effect,15,muted);
        hits.push_back({r,why.empty()?Fn([=]{order(Research,k,0);}):Fn{},num(item.cost)+" science"});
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
    const char* headers[]={"Your first three turns","Reading the atlas","Building a nation","Treaties and beliefs","Winning a battle","Six ways to win"};
    const char* lines[][3]={
        {"Select your capital. Press B for Terraces or enable the governor to build automatically. Press R and choose Writing to unlock academies. Neither costs orders.",
        "Select your capital again. Right-click a friendly border hex to march the garrison. Right-click adjacent empty land to claim it for 12 credits. Claim leaves one guard.",
        "Select the new hex and fortify it, or march there from behind. Claim again. At least three hexes from any city, spend 45 credits and 5 ore to found a city."},
        {"Click a tile to inspect it. Colored borders mark ownership. A shield counts troops. Dark terrain is remembered. Deep blue hides unexplored land. Writing unlocks surveys.",
        "Gold wheat feeds cities. Brown iron yields ore. Ruins earn culture. Violet crystals speed research. Nearby forests and hills boost work. Stripes mark a temporary disaster.",
        "Scroll to zoom. Drag to pan. Press M for the atlas, H for your capital and Space to hide the sidebar. C lists cities. J opens the journal. Esc closes a panel."},
        {"Reassign the workforce to specialize. Terraces and residences add room. Changing projects discards work. Iron and rare earths last 42 productive turns.",
        "One credit supports six troops per turn. If the treasury runs dry, garrisons shrink. Trade, markets and taxes raise income. Keep reserves for expansion.",
        "High taxes, crowding and disasters lower loyalty. Low loyalty cuts output. Hold festivals or build residences to prevent revolts. Repair damaged cities or wait."},
        {"D opens Relations. Offer trade, then peace. Combining them earns favor each round. Send aid to improve opinion. Human rivals accept offers on their own turn.",
        "Use P for taxes, government and beliefs. A republic creates culture. Build a sanctuary, then right-click a nearby rival tile to convert it over several orders.",
        "Computing opens espionage. Send a spy to reveal a rival and steal research. Sabotage delays their capital. An embargo closes trade. Peace blocks hostile orders."},
        {"Move troops to your frontier with a right-click on friendly territory. Rally draws reserves from neighboring land. March up to four connected hexes, or seven with Engines.",
        "Right-click an adjacent defender to review odds before committing. Hills, forests, walls, veterans and technology matter. A paid general improves your chances.",
        "Take command to play four minutes in 3D. Secure posts or destroy the HQ. Combat is against an AI garrison. A completed result changes the campaign. Withdrawal cancels the sortie."},
        {"Conquer rival cities, accumulate wealth, discover stellar physics, build cultural influence, earn diplomatic favor or complete a colony ship. Press V for exact targets.",
        "Guilds and power grids speed construction. Use Rocketry for a station, then Fusion for a lunar base. The colony ship needs 40 ore at the start.",
        "Partners share vision and victory. Highest legacy score at round 120 breaks a long stalemate. Population, territory, armies, science, culture, wealth, space and favor count."}
    };
    for(int i=0;i<6;++i)button({228,243+66.f*i,291,54},headers[i],[=]{guide=i;},guide==i?2:0);
    text(568,266,633,headers[guide],27,gold,2);
    for(int i=0;i<3;++i){
        float y=321+i*112.f;
        text(568,y+11,44,"0"+num(i+1),16,mint,3);
        text(610,y,585,lines[guide][i],18,paper,0,0,107);
    }
    button({568,701,221,48},guide==5?"Return":"Next chapter",[&]{if(guide==5)panel=None;else ++guide;},1);
    text(840,725,363,"F5   Archive      /      F9   Restore",15,muted,3,2);
}
void Client::fightPanel(){
    auto f=forecast(w,selection,target);auto& t=w.tiles[target];
    text(230,243,926,(t.pop?cityName(t):string(terrainNames[t.terrain])+" "+num(target+1))+"    /    "+(t.owner<0?string("Independent"):nations[t.owner]),23,paper,2);
    text(230,305,451,"Your strength    "+num(f.attack),20,mint,1);
    text(729,305,478,"Defender    "+num(f.defense),20,red,1,2);
    meter(230,342,976,f.attack,f.attack+f.defense);
    text(230,382,974,"Strength includes veteran troops, research, terrain and city defenses. One soldier stays behind.",17,muted);
    action({230,426,306,58},"Auto-resolve    "+num(f.odds)+"%",Assault,selection,target);
    action({565,426,306,58},"General    "+num(min(98,f.odds+12))+"%   /   12 cr",Delegate,selection,target);
    string why=check(w,Assault,selection,target);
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
    if(p==Industry&&(selection<0||w.tiles[selection].owner!=w.active||!w.tiles[selection].pop)){toast("Select one of your cities to produce.");return;}
    if(p==Foreign&&(rival>=w.players||rival==w.active))rival=(w.active+1)%w.players;
    if(p==Guide)guide=0;
    panel=p;
}
void Client::saveTurn(){
    if(save(w,autosave()))haveSave=true;
    else toast("Autosave failed. Use F5 to retry a manual archive.");
}
void Client::enter(){
    hidden=overview=false;panel=None;message.clear();
    if(w.winner>=0){page=Finished;return;}
    page=Map;cam.r=69;focus(capital(w,w.active));
}
void Client::open(bool archive){
    if(!load(w,archive?manual():autosave())){toast("Cannot load this save. Try another archive.");return;}
    panel=None;
    if(w.humans>1&&w.winner<0)page=Pass;
    else enter();
}
void Client::endTurn(){
    int before=w.active;panel=None;message.clear();
    do{
        advance(w);
        if(w.winner>=0||w.human(w.active))break;
        computer(w);
    }while(w.winner<0);
    saveTurn();
    if(w.winner<0&&w.humans>1&&before!=w.active)page=Pass;
    else if(w.winner<0&&w.tiles[selection].owner==w.active){
        target=-1;
    }else enter();
}
void Client::order(Action a,int i,int j){
    string error=act(w,a,i,j);
    if(!error.empty()){toast(error);return;}
    if(a==Workforce||a==Build||a==Research||a==Assault||a==Delegate||a==Convert)panel=None;
    if(a==Claim||a==March||((a==Assault||a==Delegate||a==Convert)&&w.tiles[j].owner==w.active)){
        selection=j;
        if(w.tiles[j].pop)toast(cityName(w.tiles[j])+" selected.");
    }
    if(a==Claim)toast("Land claimed. Fortify or bring more troops to expand again.");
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
    if(t.owner==w.active)order(March,selection,j);
    else if(t.owner<0&&!t.army)order(Claim,selection,j);
    else{
        auto reason=check(w,Assault,selection,j);
        if(!reason.empty()&&!check(w,Convert,selection,j).empty()){toast(reason);return;}
        target=j;show(Conflict);
    }
}
void Client::click(Pt p,bool right){
    if(!right)for(auto it=hits.rbegin();it!=hits.rend();++it)if(it->rect.has(p)){
        auto fn=it->fn;if(fn)fn();else if(!it->tip.empty())toast(it->tip);
        return;
    }
    if(panel!=None||page!=Map||p.y<80||p.y>817||(!hidden&&p.x>=1098))return;
    int j=pick(cam,p.x,p.y);if(j<0)return;
    if(right){engage(j);return;}
    if(!(w.tiles[j].seen&(1<<w.active))){toast("Uncharted land. Expand or use Survey.");return;}
    selection=j;target=-1;
}
void Client::key(int k){
    if(panel!=None){if(k==VK_ESCAPE)panel=None;return;}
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
    if(panel!=Conflict||!check(w,Assault,selection,target).empty())return;
    auto path=root/L"Theater.exe";auto f=forecast(w,selection,target);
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
    click({110,600});click({1070,786});expect(page==Map&&selection==starts[0],"Capital focus");
    photo(L"map.png");click({1188,522});expect(panel==Industry,"Production controls");photo(L"production.png");click({976,731});expect(w.tiles[selection].governor,"Governor enabled");
    click({350,287});
    expect(w.tiles[selection].project==Farm&&panel==None,"Assign terraces");
    render();click({1233,752});expect(panel==Workers,"Workforce controls");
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
    start(w,15483,2,4,1,false,1);enter();
    for(int i=0;i<Limit&&page==Map;++i){computer(w);if(w.winner>=0){enter();break;}endTurn();}
    expect(page==Finished&&w.winner>=0,"Campaign reaches end screen");photo(L"finish.png");
    key(VK_RETURN);expect(page==Home,"Returned to title");
    report<<"Empires 1.0.0 verification complete"<<std::endl;return 0;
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
    case WM_TIMER:if(!IsIconic(hwnd))InvalidateRect(hwnd,nullptr,FALSE);return 0;
    case WM_KEYDOWN:if(!(data&(1<<30))||key==VK_LEFT||key==VK_RIGHT||key==VK_UP||key==VK_DOWN)a.key(int(key));break;
    case WM_LBUTTONDOWN:case WM_RBUTTONDOWN:case WM_MBUTTONDOWN:
        move();a.down=a.last=a.mouse;a.drag=msg==WM_LBUTTONDOWN?1:msg==WM_RBUTTONDOWN?2:3;a.moved=false;SetCapture(hwnd);break;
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
        a.zoom(powf(1.16f,GET_WHEEL_DELTA_WPARAM(key)/120.f),point(p.x,p.y));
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
        WNDCLASSW wc{};wc.hInstance=instance;wc.lpfnWndProc=empire::process;wc.lpszClassName=L"AbnerEmpires";
        wc.hIcon=LoadIcon(instance,MAKEINTRESOURCE(1));wc.hCursor=LoadCursor(nullptr,IDC_ARROW);
        RegisterClass(&wc);
        RECT work{};SystemParametersInfo(SPI_GETWORKAREA,0,&work,0);
        int width=std::min(1456L,work.right-work.left),height=std::min(940L,work.bottom-work.top);
        a.hwnd=CreateWindow(wc.lpszClassName,L"Abner Empires   /   1.0.0",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,width,height,nullptr,nullptr,instance,nullptr);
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
