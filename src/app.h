#pragma once
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <d3d11.h>
#include <d2d1.h>
#include <dwrite.h>
#include <wrl/client.h>
#include <stdexcept>
#include <map>
#include "game.h"

namespace riven {
using Microsoft::WRL::ComPtr;
inline void check(HRESULT hr){ if(FAILED(hr))throw std::runtime_error("Graphics initialization failed ("+std::to_string(hr)+")"); }
struct Rect {
    float x,y,w,h;
    bool has(V m)const{return m.x>=x&&m.x<x+w&&m.z>=y&&m.z<y+h;}
    D2D1_RECT_F box()const{return {x,y,x+w,y+h};}
};
struct View {
    Landscape area;
    float w=1440,h=850,span=62,pitch=.75f,up=.66f;
    V center={25,89};
    float scale()const{return w/span;}
    float yaw=0,tilt=0;
    V right{1,0};
    bool intro=true;
    // Frame the ground between the resource bar and the row of shortcuts.
    static constexpr float top=62,bottom=164;
    float playHeight()const{return max(1.f,h-top-bottom);}
    float lift()const{return up*clamp((87-span)*.054f,0.f,3.35f);}
    float offset()const{return intro?0:lift()+(top-bottom)*.5f/scale();}
    V screen(V p,float y=0)const{
        V d=p-center;
        return {w*.5f+dot(d,right)*scale(),h*.5f+(dot(d,perp(right))*pitch-y*up+offset())*scale()};
    }
    V world(V p)const{
        V a=center+right*((p.x-w*.5f)/scale())+perp(right)*(((p.z-h*.5f)/scale()-offset())/pitch);
        V hit=a;
        for(int i=0;i<3;++i)hit=a+perp(right)*(area.height(hit)*up/pitch);
        return hit;
    }
    float maxSpan()const{return max(area.W+4.f,(area.H+2.f)*w/playHeight());}
    bool overview()const{return !intro&&span>=maxSpan()-.01f;}
    V beaconLabel(V p)const{return screen(p,area.height(p))-V{0,max(21.f,4*scale()*up+14)};}
    V flagLabel(V p)const{return screen(p,area.height(p))-V{0,max(25.f,3.4f*scale()*up+18)};}
    void adjust(){
        span=clamp(span,15.f,maxSpan());
        // Ease out of a tilted or rotated view before reaching the full map.
        float orbit=clamp((176-span)/72,0.f,1.f);
        orbit*=orbit*(3-2*orbit);
        right=unit(yaw*orbit);
        float base=asinf(clamp(.56f+.00265f*span,.59f,1.f));
        pitch=sinf(clamp(base+tilt*orbit,.23f,pi*.5f));up=sqrtf(max(0.f,1-pitch*pitch));
        if(intro)return;
        // Clamp the whole projected footprint. Center any axis that fits in full.
        V forward=perp(right);
        float halfX=span*.5f,halfZ=playHeight()/(2*scale()*pitch);
        float dx=min(area.W*.5f,fabsf(right.x)*halfX+fabsf(forward.x)*halfZ);
        float dz=min(area.H*.5f,fabsf(right.z)*halfX+fabsf(forward.z)*halfZ);
        V shift=forward*(lift()/pitch),target=center-shift;
        center=V{clamp(target.x,dx,area.W-dx),clamp(target.z,dz,area.H-dz)}+shift;
    }
    float targetSpan=0;
    V wheelPixel{};
    void zoomStep(float seconds){
        if(!targetSpan)return;
        targetSpan=clamp(targetSpan,15.f,maxSpan());
        V ground=world(wheelPixel);
        span+=(targetSpan-span)*(1-expf(-19*seconds));
        if(fabsf(span-targetSpan)<.035f){span=targetSpan;targetSpan=0;}
        adjust();
        // Anchor at the picked terrain height, then respect map edges.
        V delta=screen(ground,area.height(ground))-wheelPixel;
        center+=(right*delta.x+perp(right)*(delta.z/pitch))/scale();
        adjust();
    }
    void focus(V p){
        targetSpan=0;span=min(span,73.f);center=p;adjust();
    }
    V savedCenter=area.home(0);
    float savedSpan=48,savedYaw=0,savedTilt=0;
    void toggleMap(){
        targetSpan=0;
        if(overview()){
            center=savedCenter;span=savedSpan;yaw=savedYaw;tilt=savedTilt;
        }else{
            savedCenter=center;savedSpan=span;savedYaw=yaw;savedTilt=tilt;
            span=maxSpan();center=area.middle;yaw=tilt=0;
        }
        adjust();
    }
    Rect mini()const{return {24,h-150,208,130};}
    V miniPoint(V p)const{Rect b=mini();return {b.x+p.x*b.w/area.W,b.y+p.z*b.h/area.H};}
    V miniWorld(V m)const{Rect b=mini();return {(m.x-b.x)*area.W/b.w,(m.z-b.y)*area.H/b.h};}
};
struct Instance {float x,y,z,scale,cs,sn,side,flash,kind,progress,moving,value;};
struct Vertex {float x,y,z,nx,ny,nz,r,g,b,tag;};
struct Piece {UINT start=0,count=0;};
struct Renderer {
    ComPtr<ID3D11Device> device;
    ComPtr<ID3D11DeviceContext> ctx;
    ComPtr<IDXGISwapChain> swap;
    ComPtr<ID3D11Texture2D> frame,color,overviewTerrain;
    float terrainTime=-1;
    ComPtr<ID3D11RenderTargetView> rtv;
    ComPtr<ID3D11DepthStencilView> depth,shadow;
    ComPtr<ID3D11ShaderResourceView> shadowTex;
    ComPtr<ID3D11SamplerState> sample;
    ComPtr<ID3D11InputLayout> input;
    ComPtr<ID3D11Buffer> vertices,instances,params;
    size_t instanceCapacity=0;
    ComPtr<ID3D11VertexShader> vs,light;
    ComPtr<ID3D11PixelShader> ps;
    ComPtr<ID3D11RasterizerState> raster;
    ComPtr<ID3D11BlendState> translucent;
    ComPtr<ID3D11DepthStencilState> readDepth;
    ComPtr<ID2D1Factory> factory;
    ComPtr<ID2D1RenderTarget> ui;
    ComPtr<IDWriteFactory> fonts;
    ComPtr<ID2D1SolidColorBrush> ink;
    ComPtr<ID2D1Bitmap> map;
    std::map<int,ComPtr<IDWriteTextFormat>> styles;
    static constexpr int Dome=MeshCount+1;
    std::array<Piece,Dome+1> piece;
    std::array<vector<Instance>,Dome+1> batches;
    vector<Instance> scenery;
    UINT width=0,heightPx=0,samples=4;
    float dpi=1;
    bool software=false;
    void init(HWND window,Game& g);
    void bake(Game& g);
    void bakeMap(const Landscape& area);
    void resize(UINT w,UINT h,View& view);
    void draw(Game& g,const View& v,float clock,bool menu,int ghost,V site,bool valid);
    void save(const char* name);
};
enum Action {Start=1,Mode,Help,Pause,Reset,Sound,All,Center,Worker,Repeat,Cancel,Stop,Build,Back,Exit,Speed,Scout,Headquarters,MapView,EdgePan,FixedHQ,
    ManualControls=23,ManualRoles,ManualField,ManualModes,
    BatchOne=30,BatchFive,BatchTen,AllSites,LocalPower,CancelSite,MapChoice=40,Level=45,
    Suggest=60,Buy=100,Construct=200,Jump=300,
    QueueMode=310,IdlePanel,IdleNext,IdlePrevPage,IdleNextPage,Finished,
    BalancedMode,DefenseMode,AttackMode,Practice,LessonFocus,LessonBack,LessonNext,
    FlagMode,HillMode,SiegeMode,OurFlag,TheirFlag,PlayerCount=350,IdleUnit=1000};
enum Lesson {Orientation,FirstWorker,FirstMine,FirstReactor,FirstFactory,FirstTank,
    FirstOrders,FirstStance,FirstBeacon,Ready};
struct Hot {Rect rect;int id;string hint;};
struct App {
    HWND window{};
    const char* record=nullptr;
    Game game;
    Renderer r;
    View v;
    float clock=0,acc=0,pingTime=0,notice=0,speed=1;
    bool menu=true,paused=false,help=false,sound=true,build=false;
    bool edgePan=true;
    int manual=ManualControls;
    int changedBeacon=-1;
    float beaconTimer=0;
    float edgeTime=0;
    V panDirection{},panRest{};
    bool waitForMotion=false;
    void restCamera(){
        waitForMotion=true;panRest=mouse;edgeTime=0;panDirection={};
    }
    V pointerPan(float seconds,bool inside);
    Entity* previewTarget();
    V mouse{},down{},ping{},pan{};
    int drag=0,ghost=-1,hover=0;
    int batch=1;
    bool queueMode=false,idleOpen=false;
    int idlePage=0;
    static constexpr int idleRows=6;
    std::map<int,float> completed;
    int lesson=Orientation;
    bool practicedOrders=false,practicedStance=false;
    bool lessonDone();
    void focusLesson();
    vector<int> idleUnits()const;
    string message;
    vector<int> selected;
    vector<int> groups[10];
    vector<Hot> buttons;
    Entity* first();
    vector<Entity*> producers();
    Entity* pick(V m,bool own);
    bool chosen(int i) const{return std::find(selected.begin(),selected.end(),i)!=selected.end();}
    void reset(MatchMode mode);
    void advance(float seconds);
    void draw();
    void hud();
    void action(int id);
    void key(int code);
    void mouseDown(int button,bool dbl);
    void mouseUp(int button);
    void zoom(float factor);
    void navigate(float seconds,V keys,bool inside);
    void notify(string s);
    void audio(int index);
    void order(V from,V to,bool line,bool mini);
    void select(Kind k);
    void testClient();
};
}
