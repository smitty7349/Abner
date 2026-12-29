#include "minis.h"
#ifndef EMPIRES_HEADLESS
#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <map>
#include <wrl/client.h>

namespace empire {
namespace {
using Microsoft::WRL::ComPtr;
using P=D2D1_POINT_2F;
using Color=unsigned;
constexpr Color outline=0x10212a, steel=0xaabfc2, shade=0x516875, light=0xfff0be,
    bronze=0xb3683c, skin=0xe6a570, leather=0x734332, sun=0xffc45c;
Color team(int side){return side<0?0xf8efd6:colors[side];}
Color dark(Color c){return (c>>1)&0x7f7f7f;}

// All the poses fit a 60-unit high silhouette. Local coordinates make the same
// art available to compatible bitmap targets, the live board and training UI.
struct Pen {
    ID2D1RenderTarget* rt;
    ComPtr<ID2D1Factory> factory;
    ComPtr<ID2D1SolidColorBrush> brush;
    std::map<Color,ComPtr<ID2D1LinearGradientBrush>> metals;
    bool relief=false;
    P at{};
    float k=1;
    explicit Pen(ID2D1RenderTarget* target):rt(target) {
        rt->GetFactory(&factory);
        rt->CreateSolidColorBrush(D2D1::ColorF(0u),&brush);
    }
    ID2D1SolidColorBrush* color(Color c,float alpha=1){
        brush->SetColor(D2D1::ColorF(c,alpha));
        return brush.Get();
    }
    P loc(float x,float y)const{return {at.x+x*k,at.y+y*k};}
    ID2D1Brush* bevel(Color c,P start,P end){
        if(!relief||c==outline)return color(c);
        auto& paint=metals[c];
        if(!paint){
            auto mid=D2D1::ColorF(c);
            D2D1_GRADIENT_STOP stops[]={
                {0,{.29f+.71f*mid.r,.27f+.73f*mid.g,.18f+.82f*mid.b,1}},
                {.36f,mid},
                {1,{.56f*mid.r,.63f*mid.g,.09f+.63f*mid.b,1}}
            };
            ComPtr<ID2D1GradientStopCollection> spectrum;
            if(FAILED(rt->CreateGradientStopCollection(stops,3,&spectrum))||
               FAILED(rt->CreateLinearGradientBrush({start,end},spectrum.Get(),&paint)))return color(c);
        }
        paint->SetStartPoint(start);
        paint->SetEndPoint(end);
        return paint.Get();
    }
    void line(float x,float y,float u,float v,Color c,float width,float alpha=1){
        rt->DrawLine(loc(x,y),loc(u,v),color(c,alpha),width*k);
    }
    void rod(float x,float y,float u,float v,Color c,float width){
        line(x,y,u,v,outline,width+3);
        line(x,y,u,v,c,width);
    }
    void oval(float x,float y,float rx,float ry,Color c,float alpha=1){
        ID2D1Brush* fill=alpha<1?color(c,alpha):bevel(c,loc(x-rx,y-ry),loc(x+rx,y+ry));
        rt->FillEllipse({loc(x,y),k*rx,k*ry},fill);
    }
    void disc(float x,float y,float r,Color c){
        oval(x,y,r+1.5f,r+1.5f,outline);oval(x,y,r,r,c);
    }
    void shape(Color c,std::initializer_list<P> vertices,float rim=0){
        ComPtr<ID2D1PathGeometry> path;
        ComPtr<ID2D1GeometrySink> sink;
        if(FAILED(factory->CreatePathGeometry(&path))||FAILED(path->Open(&sink)))return;
        auto p=vertices.begin();
        P a=*p,b=*p;
        sink->BeginFigure(loc(p->x,p->y),D2D1_FIGURE_BEGIN_FILLED);
        for(++p;p!=vertices.end();++p){
            sink->AddLine(loc(p->x,p->y));
            a.x=std::min(a.x,p->x);a.y=std::min(a.y,p->y);
            b.x=std::max(b.x,p->x);b.y=std::max(b.y,p->y);
        }
        sink->EndFigure(D2D1_FIGURE_END_CLOSED);
        if(FAILED(sink->Close()))return;
        if(rim>0)rt->DrawGeometry(path.Get(),color(outline),rim*k*.86f);
        rt->FillGeometry(path.Get(),bevel(c,loc(a.x,a.y),loc(b.x,b.y)));
    }
};

// Shared boots, brigandine and shaded face anchor the three foot figures.
void foot(Pen& p,Color tunic){
    p.rod(-5,10,-9,25,shade,6);p.rod(4,9,7,25,leather,6);
    p.oval(-8,26,7,3,outline);p.oval(9,26,7,3,outline);
    p.line(-11,19,-6,20,light,1.8f);p.line(4,20,9,19,light,1.8f);
    p.shape(dark(tunic),{{-10,-6},{6,-8},{11,13},{-1,16},{-12,13}},4);
    p.shape(tunic,{{-10,-5},{-2,-9},{1,8},{-11,11}});
    p.line(-10,9,9,6,outline,4);p.line(-2,8,2,7,sun,3);
}
void face(Pen& p,float x,float y){
    p.disc(x,y,8,bronze);
    p.shape(skin,{{x-3,y-6},{x+7,y-5},{x+9,y+1},{x+6,y+6},{x-2,y+5}});
    p.oval(x+4,y+1.4f,1.15f,1.6f,outline);
    p.line(x+1.5f,y-.5f,x+5,y-1,leather,1);
    p.line(x+1,y+5,x+6,y+4,leather,2);
}
void infantry(Pen& p,Color c,float a){
    p.shape(dark(c),{{-7,-5},{-16,-3},{-20,15},{-3,9}},3);
    foot(p,c);
    // Broad steel helm, horsehair crest, long spear and painted kite shield.
    p.shape(c,{{3,-18},{-3,-28},{-11,-28},{-17,-20+a},{-9,-22},{-6,-18}},3);
    face(p,0,-11);
    p.shape(steel,{{-10,-11},{-9,-18},{-5,-22},{2,-23},{9,-17},{12,-13},{-4,-11},{-5,-6},{-10,-7}},3);
    p.shape(0xf8efd6,{{-6,-14},{-4,-20},{1,-22},{3,-14}});
    p.line(-9,-11,11,-14,outline,2.2f);
    p.line(-9,-13,10,-16,light,.9f);
    p.oval(-7,-10,1,1,sun);
    p.line(5,-19,8,-16,shade,1.1f);
    p.line(-8,-7,0,-2,steel,4);
    p.rod(9,1,17,4,leather,5);
    p.rod(15,27,21,-21,0xcf8a4b,2.7f);
    p.shape(steel,{{21,-29},{25,-19},{20,-15},{16,-20}},3);
    p.shape(light,{{21,-29},{20,-16},{16,-20}});
    p.shape(c,{{20,-16},{28,-14+a},{20,-9}},2);
    p.disc(17,4,3,skin);
    p.shape(c,{{-22,-1},{-10,-5},{1,-2},{0,10},{-9,19},{-20,14}},4);
    p.shape(dark(c),{{-10,-4},{0,-2},{-1,10},{-9,18}});
    p.line(-20,1,-10,-2,light,2);
    p.line(-18,12,-10,16,dark(c),1.4f);
    p.line(-3,9,-9,15,c,1.2f);
    for(P q:std::initializer_list<P>{{-20,2},{-2,1},{-17,12},{-10,16}})p.oval(q.x,q.y,.85f,.85f,light);
    p.shape(outline,{{-17,7},{-10,0},{-3,5},{-10,13}});
    p.shape(light,{{-13,7},{-10,3},{-7,6},{-10,10}});
}
void ranger(Pen& p,Color c,float a){
    for(int i=0;i<3;++i){
        float x=-22.f+4*i;
        p.rod(x,-16-2.f*i,-8,5,0xc49868,1.4f);
        p.line(x,-16-2.f*i,x+3,-11-2.f*i,light,3);
    }
    p.shape(leather,{{-21,-8},{-12,-12},{-3,4},{-11,10}},3);
    foot(p,0x566943);
    p.shape(0x285844,{{-8,-8},{-16,3},{-24,18},{-14,16},{4,0}},3);
    p.shape(c,{{-9,-7},{-8,-1},{-18,13},{-14,2}});
    p.shape(0x367457,{{-16,-21},{-6,-26},{2,-26},{10,-16},{7,-5},{-10,-3},{-13,-13}},3);
    p.shape(0x80a563,{{-13,-21},{-3,-25},{-9,-16},{-11,-9}});
    p.oval(2,-13,7,8,outline);
    p.oval(4,-13,4.5f,5,skin);p.oval(5,-14,1.3f,1.8f,outline);
    p.shape(c,{{-8,-9},{5,-12},{9,-5},{-6,-1}});
    p.line(-7,-7,3,-9,light,1);
    p.line(-11,-18,-6,-23,0xc3d685,1);
    p.line(-9,8,-15,14,steel,1.1f);
    p.rod(5,0,22,-5,0x639967,5);p.disc(22,-5,3,skin);
    p.rod(-7,1,-14,5,0x639967,5);p.rod(-14,5,-5,-4,leather,4);
    p.disc(-5,-4,3,skin);
    float y=-5+a;
    p.line(12,y-19,-4,y,light,1.4f);p.line(-4,y,14,y+20,light,1.4f);
    p.line(-9,y,30,y-1,outline,2.8f);p.line(-9,y,30,y-1,light,1.2f);
    p.shape(steel,{{34,y-1},{25,y-5},{26,y+2}},2);
    p.shape(0xecaa51,{{11,y-21},{20,y-15},{25,y-5},{24,y+8},{14,y+21},{20,y+6},{20,y-8}},2.5f);
}
void worker(Pen& p,Color c,float a){
    foot(p,c);
    p.shape(leather,{{-15,-8},{-6,-6},{-6,7},{-15,9},{-18,2}},3);
    p.line(-15,-5,-14,1,sun,2);
    p.line(-7,-4,6,10,0x864a2e,4);
    p.line(6,-1,17,6,outline,8);
    p.line(6,-1,17,6,light,5);
    face(p,-2,-11);
    p.shape(0xdf7d22,{{-13,-12},{-12,-19},{-6,-24},{2,-24},{8,-19},{9,-13}},3);
    p.shape(0xffcf4b,{{-11,-13},{-9,-19},{-5,-22},{3,-22},{7,-13}});
    p.line(-5,-23,-4,-14,light,3);
    p.rod(-15,-11,12,-14,sun,3);
    p.line(-14,-12,11,-15,light,.8f);
    p.oval(3,-19,2.8f,3,0x795236);
    p.oval(3,-19,2.1f,2.2f,0xfffaab);
    p.line(1,16,7,16,light,1.2f);
    // The miner's mattock rises over one shoulder.
    float x=18+a*2,y=-17+a;
    p.rod(2,19,x+2,y-4,0xca8342,3);
    p.shape(steel,{{x-7,y-10},{x+3,y-5},{x+10,y+2},{x+14,y+11},
                  {x+6,y+6},{x+4,y+2},{x-10,y-4}},3);
    p.shape(0xf7f0dc,{{x-7,y-10},{x+3,y-5},{x+10,y+2},{x+2,y-2},{x-8,y-7}});
    p.disc(12,-1,3.2f,skin);
    p.rod(-10,-1,-7,5,light,6);p.rod(-7,5,5,10,skin,5);
    p.disc(6,10,3.5f,0xa95c31);
    p.line(-5,-2,-3,4,c,3);
    p.line(-8,4,-5,5,light,1);
}
// The cream canvas, high pennant and walking guide distinguish settlers from
// both a mounted scout and a worker, even when their badges share one hex.
void settler(Pen& p,Color c,float a){
    p.rod(-33,6,-33,-28,bronze,2.5f);
    p.shape(c,{{-33,-27},{-24,-29},{-10,-26+a*2},{-17,-22+a},{-11,-17+a*2},{-24,-19},{-33,-16}},3);
    p.shape(light,{{-29,-23},{-25,-27},{-21,-23},{-25,-20}});
    p.disc(-33,-28,2,sun);
    // Covered handcart with canvas hoops, a timber bed and iron-rimmed wheels.
    p.disc(-5,15,8,leather);
    p.rod(-4,11,14,9,bronze,3);
    p.shape(0xf7e1b3,{{-38,5},{-36,-5},{-32,-10},{-26,-12},{-9,-14},{-3,-11},{1,-5},{2,5},{-12,9}},4);
    p.shape(0xfff5d1,{{-33,-5},{-28,-9},{-11,-11},{-15,-6},{-33,-2}});
    p.shape(leather,{{-12,5},{-11,-5},{-8,-10},{-4,-8},{-1,-3},{0,5}},2);
    p.shape(outline,{{-10,4},{-8,-5},{-6,-7},{-3,-4},{-2,4}});
    for(float x:{-32.f,-22.f}){
        p.line(x,4,x+1,-5,bronze,2);
        p.line(x+1,-5,x+5,-11,bronze,2);
    }
    p.shape(0xb97139,{{-38,3},{-11,5},{3,2},{2,12},{-11,17},{-37,14}},4);
    p.shape(c,{{-37,4},{-12,6},{-12,11},{-36,9}});
    p.line(-36,4,-13,6,light,1.3f);
    p.disc(-23,17,11,shade);p.disc(-23,17,8,leather);
    for(int i=0;i<3;++i){
        float angle=i*1.0472f+a*.14f;
        float dx=8*std::cos(angle),dy=8*std::sin(angle);
        p.line(-23-dx,17-dy,-23+dx,17+dy,sun,2);
    }
    p.disc(-23,17,3,c);
    // A rolled blanket sits across the pack. The team scarf trails in the wind.
    p.rod(19,12,14+a,25,leather,5);p.rod(24,12,28-a,25,shade,5);
    p.oval(15+a,26,6,3,outline);p.oval(30-a,26,6,3,outline);
    p.shape(c,{{14,-2},{26,-1},{31,15},{13,16}},4);
    p.line(15,11,29,9,leather,3);
    p.shape(0xa25a31,{{4,-6},{16,-5},{14,12},{3,10}},3);
    p.rod(5,-5,13,-5,0xd79950,7);p.disc(5,-5,3.5f,light);
    p.line(8,-1,8,10,sun,1.6f);
    p.rod(22,1,12,9,c,6);p.disc(12,9,3,skin);
    face(p,21,-9);
    p.shape(0xc38c4a,{{12,-13},{15,-21},{24,-22},{30,-14}},3);
    p.rod(7,-12,35,-15,sun,3);
    p.shape(c,{{16,-4},{27,-3},{21,3},{11,-1},{5,2+a*2},{10,-5+a}},2);
    p.rod(28,2,34,6,leather,4);p.rod(33,26,36,-5,bronze,2.5f);
    p.disc(35,6,3,skin);
}
void scout(Pen& p,Color c,float a){
    p.shape(0x4a322e,{{-14,1},{-25,-1},{-33,6},{-36,19+a},{-26,12},{-20,12}},3);
    p.rod(-10,10,-5,24,leather,5);p.rod(11,8,22,18,leather,5);
    p.rod(22,16,19,24,leather,4);
    p.shape(0xb25c36,{{-23,5},{-18,-2},{5,-1},{11,-13},{22,-20},{23,-14},
        {31,-16},{29,-10},{36,-2},{33,4},{24,-1},{18,12},{7,16},
        {10,26},{4,26},{-2,14},{-13,13},{-18,25},{-24,25},{-20,14}},4);
    p.shape(0xe39156,{{-21,7},{-17,0},{8,1},{18,-12},{9,10}});
    p.shape(0x3f2d2a,{{0,0},{6,-10},{16,-17},{20,-15},{10,-6},{7,1}});
    p.shape(0xffefce,{{26,-10},{28,-10},{35,-2},{32,-1}});
    p.oval(25,-7,1.7f,1.7f,outline);
    p.oval(24.6f,-7.6f,.65f,.65f,light);
    p.oval(32,-.7f,1,.8f,leather);
    p.line(27,-4,32,-1,light,1.3f);
    p.line(24,-1,30,-8,c,2);p.line(10,-5,27,0,outline,1.8f);
    p.line(-26,26,-17,26,outline,4);p.line(3,26,13,26,outline,4);
    p.shape(c,{{-17,-3},{2,-1},{1,10},{-15,8}},3);
    p.shape(dark(c),{{-16,0},{1,4},{-15,8}});
    p.shape(c,{{-9,-17},{-30,-14+a},{-24,-11+a},{-28,-8+a},{-11,-9}},3);
    p.rod(-6,-11,-5,1,shade,9);
    p.rod(-6,-1,2,5,leather,5);p.rod(2,4,0,12,leather,5);
    p.line(-2,12,5,12,outline,3);
    p.rod(-8,-9,9,-4,c,5);p.disc(10,-4,2.2f,skin);
    p.disc(-5,-17,6,skin);p.line(-4,-18,0,-18,outline,2);
    p.oval(-2,-15,1,1.25f,outline);
    p.line(-9,-17,-9,-13,bronze,2);
    p.shape(c,{{-14,-23},{-8,-28},{0,-26},{4,-21},{-11,-18}},3);
    p.line(-12,-19,4,-22,light,2);
    p.line(-10,-23,-7,-26,light,1);
    p.line(0,-8,-6,-8,light,1.2f);
    p.line(-33,12,-28,5,bronze,1.6f);
}
void tank(Pen& p,Color c,float a){
    p.rod(-17,-4,-17,-27,steel,1.5f);
    p.shape(c,{{-17,-27},{-30,-25+a},{-27,-20+a},{-30,-17+a},{-17,-19}},2.8f);
    // Two distinct track runs under the glacis.
    p.shape(shade,{{-26,8},{7,3},{31,10},{29,20},{18,23},{-15,13}},4);
    p.shape(0x263f44,{{-36,5},{-1,11},{13,19},{6,27},{-28,21},{-36,15}},4);
    for(int i=0;i<4;++i){
        float x=-28+i*9.f,y=14+i*1.8f;
        p.disc(x,y,4.4f,shade);
        p.oval(x,y,2.2f,2.2f,outline);
        p.oval(x,y,1.15f,1.15f,steel);
    }
    p.shape(0x526852,{{-37,5},{-31,-9},{-13,-14},{21,-8},{33,6},{25,14},{7,19}},4);
    p.shape(0xa0aa83,{{-30,-8},{-12,-13},{20,-8},{5,-1}});
    p.shape(0x879372,{{5,-1},{20,-8},{32,6},{10,13}});
    p.shape(0x3b514d,{{10,13},{32,6},{25,14},{9,20}});
    p.shape(c,{{-35,1},{7,9},{9,14},{-36,5}});
    p.line(-32,2,6,9,0xd6eddf,1);
    for(int i=0;i<4;++i){
        float x=-27+i*9.f,y=3+i*1.8f;
        p.line(x,y-2,x-1,y+3,dark(c),1.15f);
        p.oval(x+1,y,1,1,light);
        p.line(15+i*3.f,14.f-i,14+i*3.f,17.f-i,outline,1);
    }
    p.line(13,6,23,2,outline,4);p.line(13,6,23,2,steel,1.8f);
    p.oval(28,5,3,2.5f,light);p.oval(10,11,3,2.5f,light);
    p.shape(0x687651,{{-21,-8},{-15,-19},{0,-22},{13,-17},{16,-5},{4,1},{-20,-3}},4);
    p.shape(c,{{-14,-18},{0,-21},{12,-17},{0,-13}});
    p.oval(-2,-17.5f,6.5f,2.75f,outline);
    p.oval(-2,-18.5f,5.2f,2.2f,0xa6b69a);
    p.line(-13,-16,-1,-13,light,1);
    p.shape(0x919f74,{{-15,-17},{0,-12},{4,-1},{-20,-5}});
    p.shape(c,{{-12,-13},{-7,-12},{-8,-5},{-14,-6}});
    p.line(3,-11,14,-14,outline,3);
    p.rod(10,-9,34,-5,shade,7);p.line(10,-11,33,-7,steel,2);
    p.rod(28,-6,36,-5,steel,8);p.oval(36,-5,2.5f,4.5f,outline);
    p.line(18,-11,17,-5,outline,1.2f);
    p.line(22,-10,21,-4,outline,1.2f);
}
void gun(Pen& p,Color c,float a){
    p.rod(-24,-3,-24,-25,bronze,2);
    p.shape(c,{{-24,-25},{-36,-24+a},{-33,-19+a},{-35,-15+a},{-24,-17}},3);
    p.disc(9,11,12,bronze);p.disc(9,11,7,outline);
    p.line(9,2,9,20,bronze,1.5f);p.line(2,11,16,11,bronze,1.5f);
    p.rod(-32,21,0,7,leather,8);
    p.rod(-36,23,-27,23,steel,5);
    p.shape(0x42545c,{{-22,-1},{-15,-9},{28,-23},{33,-13},{-7,8},{-18,7}},4);
    p.line(-16,-6,30,-20,steel,3);
    p.rod(22,-16,33,-20,shade,14);
    p.line(21,-21,31,-24,steel,3);
    p.oval(33,-20,4,8,outline);p.oval(32,-19,1.8f,4,0x445d67);
    p.line(-2,-12,3,1,sun,4);
    p.line(4,-14,9,-2,bronze,2);
    p.line(5,-14,10,-3,sun,1);
    p.line(24,-12,31,-15,outline,2);
    p.rod(-22,7,4,0,c,5);
    p.disc(-9,11,16,bronze);p.disc(-9,11,13,0xe6ad58);p.disc(-9,11,10,outline);
    for(int n=0;n<4;++n){
        float x=10*std::cos(.785398f*n),y=10*std::sin(.785398f*n);
        p.line(-9-x,11-y,-9+x,11+y,0xc58849,2.4f);
    }
    p.disc(-9,11,4.5f,c);
    p.oval(-9,11,2.2f,2.2f,light);
}
#include "formation_art.inl"
#include "fleet_art.inl"
#include "air_art.inl"
void pose(Pen& p,int kind,Color c,float a,int frame){
    if(kind>=Units){
        const int project=kind-Units;
        if(isShip(project))fleetModel(p,project,c,frame);
        else aircraftModel(p,project,c);
        return;
    }
    switch(kind){
        case Infantry:infantry(p,c,a);break;
        case Scout:scout(p,c,a);break;
        case Ranger:ranger(p,c,a);break;
        case Tank:tank(p,c,a);break;
        case Gun:gun(p,c,a);break;
        case Spear:case ShieldGuard:ancients(p,c,a,kind==ShieldGuard);break;
        case Cavalry:horsemen(p,c,a);break;
        case Ram:siegeRam(p,c,a);break;
        case Marine:case Engineer:case Rifle:case Airborne:specialist(p,kind,c,a);break;
        case AntiTank:antiTank(p,c,a);break;
        case Flak:case Car:case Supply:case Rocket:case Radar:vehicle(p,kind,c,a);break;
        case Walker:siegeWalker(p,c,a);break;
        case Worker:worker(p,c,a);break;
        case Settler:settler(p,c,a);break;
    }
}

// Draw the two idle poses once per device, including the unaligned rebels.
// Four pixels per local unit keep the detail intact at close strategic zoom.
constexpr float cellW=352,cellH=264;
// Lazy per-type pages. One row per nation. A single pose for air and sea,
// two poses for land, and three deck loads for carriers.
struct FigurePage {
    ComPtr<ID2D1Bitmap> images[4];
    bool attempted=false;
    void prepare(ID2D1RenderTarget* rt,int kind){
        if(attempted)return;
        attempted=true;
        ComPtr<ID2D1BitmapRenderTarget> sheet;
        const int frames=kind<Units?2:kind==Units+Carrier?3:1;
        D2D1_SIZE_F size={cellW*frames,cellH*(Players+1)};
        auto create=[&]{
            D2D1_SIZE_U pixels={UINT32(size.width),UINT32(size.height)};
            return rt->CreateCompatibleRenderTarget(&size,&pixels,nullptr,
                D2D1_COMPATIBLE_RENDER_TARGET_OPTIONS_NONE,sheet.ReleaseAndGetAddressOf());
        };
        if(FAILED(create()))return;
        Pen pen(sheet.Get());if(!pen.brush)return;
        pen.relief=true;
        sheet->BeginDraw();sheet->Clear(D2D1::ColorF(0u,0.f));
        for(int s=0;s<=Players;++s)for(int frame=0;frame<frames;++frame){
            pen.at={(frame+.5f)*cellW,(s+.5f)*cellH};pen.k=4;
            pose(pen,kind,team(s-1),frame?1.f:-1.f,frame);
        }
        if(FAILED(sheet->EndDraw())||FAILED(sheet->GetBitmap(&images[0])))return;
        // Linear interpolation only samples four texels. Filter by 2x at
        // each step to keep the armor and faces legible at board distance.
        for(int i=1;i<4;++i){
            size.width*=.5f;size.height*=.5f;
            if(FAILED(create()))break;
            sheet->BeginDraw();sheet->Clear(D2D1::ColorF(0u,0.f));
            sheet->DrawBitmap(images[i-1].Get(),{0,0,size.width,size.height});
            if(FAILED(sheet->EndDraw())||FAILED(sheet->GetBitmap(&images[i])))break;
        }
    }
};
struct Figures {
    ComPtr<ID2D1RenderTarget> device;
    std::array<FigurePage,Units+Projects> pages;
    ComPtr<IDWriteTextFormat> labels[4];
    FigurePage& page(ID2D1RenderTarget* rt,int kind){
        if(device.Get()!=rt){pages={};device=rt;}
        pages[kind].prepare(rt,kind);
        return pages[kind];
    }
    IDWriteTextFormat* label(IDWriteFactory* fonts,int index){
        constexpr float fontSizes[]={8.f,11.f,13.f,16.f};
        auto& f=labels[index];
        if(!f&&SUCCEEDED(fonts->CreateTextFormat(L"Segoe UI",nullptr,DWRITE_FONT_WEIGHT_BOLD,
            DWRITE_FONT_STYLE_NORMAL,DWRITE_FONT_STRETCH_NORMAL,fontSizes[index],
            L"en-us",&f))){
            f->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
            f->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            f->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
        }
        return f.Get();
    }
};
Figures& gallery(){static Figures art;return art;}
void figure(ID2D1RenderTarget* rt,int kind,int side,float x,float y,float size,float time,int aboard=0){
    int frame=kind==Units+Carrier?std::clamp(aboard,0,2):int(kind<Units&&std::sin(time*3.3f+kind)>0);
    auto& art=gallery().page(rt,kind);
    if(art.images[0]){
        D2D1_MATRIX_3X2_F transform{};rt->GetTransform(&transform);
        int mip=0;
        while(mip<3&&size*std::abs(transform._11)*(1<<mip)<107&&art.images[mip+1])++mip;
        float u=cellW/(1<<mip),v=cellH/(1<<mip);
        float row=side+1.f,w=size*cellW/480.f,h=size*cellH/480.f;
        rt->DrawBitmap(art.images[mip].Get(),{x-w,y-h,x+w,y+h},1,D2D1_BITMAP_INTERPOLATION_MODE_LINEAR,
            {frame*u,row*v,(frame+1)*u,(row+1)*v});
    }else{
        Pen pen(rt);if(!pen.brush)return;
        pen.at={x,y};pen.k=size/60;pen.relief=kind>=Units;
        pose(pen,kind,team(side),frame?1.f:-1.f,frame);
    }
}

// Distinct three-dimensional worker improvements sit above the formation.
void terrace(Pen& p){
    p.shape(0x74512c,{{-30,-4},{-2,-19},{29,-5},{29,0},{0,16},{-30,3}},2.5f);
    p.shape(0x583726,{{0,10},{29,-5},{29,0},{0,16}});
    p.shape(0xb97330,{{-30,-4},{-2,-19},{29,-5},{0,10}});
    for(int i=0;i<6;++i){
        float x=-25.f+5*i,y=-3.f+i*2.3f;
        p.line(x,y,x+24,y-13,0x776535,4);
        p.line(x,y-1,x+24,y-14,0xe6ad40,3);
        p.line(x,y-2,x+24,y-15,0xffe46c,1.6f);
    }
    p.rod(-21,2,-21,-8,bronze,2);p.rod(-1,12,-1,2,bronze,2);
    p.line(-22,-5,1,6,light,2);
    for(int i=0;i<3;++i){
        float x=12.f+5*i,y=4.f-i*2.6f;
        p.oval(x,y,5,2,0x754834);
        p.shape(sun,{{x-4,y},{x-2,y-10},{x+2,y-10},{x+4,y}},1.5f);
        p.oval(x,y-10,2.5f,1.6f,light);
        p.line(x-3,y-4,x+3,y-4,bronze,2);
    }
}
void mine(Pen& p,bool gold){
    p.shape(0x5a5960,{{-30,2},{-19,-13},{-5,-20},{11,-17},{27,-1},{16,8},{-8,12}},3);
    p.shape(0x99928b,{{-29,2},{-19,-13},{-3,-19},{-10,-8}});
    p.shape(0xe0d2b5,{{-20,-10},{-5,-20},{12,-16},{-6,-15}});
    p.shape(0x34343b,{{12,-15},{27,-1},{14,6}});
    p.shape(outline,{{-15,8},{-12,-9},{4,-10},{8,5}});
    p.rod(-14,8,-13,-9,0xbb7243,3);p.rod(7,5,5,-11,0xbb7243,3);
    p.rod(-18,-9,9,-12,0xd68c53,4);
    p.line(-9,4,-6,15,steel,2);p.line(0,3,8,13,steel,2);
    p.line(-10,9,5,7,leather,2);p.line(-8,13,8,11,leather,2);
    for(int j=0;j<4;++j){
        float x=16.f+(j%2)*6,y=8.f-(j/2)*5;
        p.shape(gold?0xffb414:j%2?0x9e5540:0xc97952,{{x-4,y},{x-2,y-6},{x+2,y-6},{x+5,y-2},{x+2,y+2}},1.5f);
        p.line(x-2,y-5,x+2,y-5,gold?0xfffa8b:light,1.5f);
    }
}
void sawmill(Pen& p){
    p.shape(0xa76538,{{-23,-10},{-1,-13},{10,-6},{10,10},{-6,12},{-23,5}},3);
    p.shape(0x72452c,{{-5,-6},{10,-8},{10,10},{-5,13}});
    p.shape(outline,{{-1,0},{5,-1},{5,11},{-1,12}});
    p.line(-18,-7,-18,6,0xe0a665,3);p.line(-10,-6,-10,10,0xe0a665,3);
    p.shape(0x8e3627,{{-29,-8},{-17,-22},{3,-18},{15,-6},{-6,-3}},3);
    p.shape(0xe4864e,{{-29,-8},{-17,-22},{3,-18},{-6,-3}});
    p.line(-18,-22,3,-18,light,1.7f);
    for(int i=0;i<3;++i){
        float x=8.f+5*i,y=11.f-3*i;
        p.rod(x,y,x+13,y-6,0xae6944,6);p.disc(x,y,3,light);
        p.oval(x,y,1,1,bronze);
    }
}
void tradingPost(Pen& p,Color flag){
    p.rod(12,-22,12,7,leather,2);
    p.shape(flag,{{12,-24},{27,-20},{12,-16}},2.8f);
    p.shape(0x965531,{{-18,-9},{16,-9},{16,11},{-18,11}},3);
    p.shape(outline,{{-15,-6},{13,-6},{13,7},{-15,7}});
    p.rod(-19,-6,-19,12,bronze,2);p.rod(16,-6,16,12,bronze,2);
    // Striped canvas and a scalloped edge over the counter.
    p.shape(light,{{-16,-19},{14,-19},{22,-5},{-24,-5}},4);
    for(int i=0;i<5;++i){
        float x=-16+i*6.f,y=-24+i*9.2f;
        Color stripe=i%2?light:0xd54833;
        p.shape(stripe,{{x,-19},{x+6,-19},{y+9.2f,-5},{y,-5}});
        p.oval(y+4.6f,-5,4.6f,3.4f,dark(stripe));
    }
    p.line(-16,-19,14,-19,light,1.5f);
    for(int i=0;i<3;++i)p.oval(-10.f+i*8,3,3.8f,3,i==1?0xa4cc41:sun);
    p.rod(-17,7,15,7,0xf9b960,3);
    p.shape(0xb76e35,{{13,3},{25,3},{25,14},{13,14}},3);
    p.line(14,4,24,13,light,1.6f);p.line(14,13,24,4,light,1.6f);
}
void solarFarm(Pen& p,float phase){
    p.disc(15,-14,8,0xffba25);
    p.oval(13,-16,4,4,0xffee80);
    for(float x:{-15.f,12.f}){
        p.rod(x,3,x,12,steel,3);p.rod(x-5,12,x+5,12,shade,3);
    }
    p.shape(0x25447e,{{-20,-14},{27,-14},{19,7},{-28,7}},4);
    p.shape(0x2677af,{{-20,-14},{9,-14},{-14,7},{-28,7}});
    for(int i=0;i<6;++i){
        float x=-20+i*9.4f;
        p.line(x,-14,x-8,7,0xb1e1ed,1.25f);
    }
    for(int i=0;i<4;++i){
        float x=-20-i*(8.f/3),y=-14+i*7.f;
        p.line(x,y,x+47,y,0xb1e1ed,1.3f);
    }
    float glow=.6f+.35f*std::sin(phase);
    p.line(-18,-6,-8,-6,light,1.8f,glow);p.line(-13,-11,-13,-1,light,2,glow);
}
// A fishing boat moored to a net pen. Water has no troops, so use the
// whole center of the hex and keep the sail recognizable at atlas zoom.
void fishery(Pen& p,Color flag,float r,float phase){
    if(r<40){
        p.shape(light,{{-5,-27},{-5,0},{-26,0}},6);
        p.shape(flag,{{1,-22},{19,0},{1,0}},5);
        p.shape(bronze,{{-31,5},{29,5},{16,17},{-19,17}},6);
        p.line(-19,21,18,21,0xb4f8e6,3);
        return;
    }
    p.oval(-6,10,26,6,outline,.45f);
    p.line(-33,10,-24,10,0xb4f8e6,1.6f);
    p.line(-24,15,-8,15,0xb4f8e6,1.3f);
    float waterline=p.at.y;
    p.at.y+=p.k*1.3f*std::sin(phase);
    p.rod(-8,4,-8,-26,bronze,1.7f);
    p.shape(flag,{{-7,-27},{8,-23},{-7,-19}},2.7f);
    p.shape(light,{{-10,-23},{-11,-2},{-30,-4}},2.9f);
    p.shape(0xe7b47a,{{-10,-23},{-11,-2},{-16,-3}});
    p.shape(0xffdfa3,{{-5,-17},{11,-2},{-5,-1}},2.6f);
    p.shape(leather,{{-32,-1},{-10,3},{17,-2},{11,8},{-9,12},{-24,9}},3.5f);
    p.shape(bronze,{{-10,3},{17,-2},{11,7},{-9,10}});
    p.line(-32,-1,-10,3,sun,2);p.line(-10,3,17,-2,light,2);
    p.at.y=waterline;
    p.shape(0x1a6873,{{-4,17},{17,8},{32,14},{11,23}},3);
    for(int j=1;j<5;++j){
        float f=j*.2f;
        p.line(-4+21*f,17-9*f,11+21*f,23-9*f,light,.9f,.78f);
        p.line(-4+15*f,17+6*f,17+15*f,8+6*f,light,.9f,.78f);
    }
    p.disc(-4,17,1.7f,sun);p.disc(11,23,1.7f,sun);p.disc(17,8,1.7f,sun);
    p.rod(32,14,32,5,light,2);
    p.disc(32,6,3.3f,0xff7548);
    p.line(29,6,35,6,light,1.7f);
}
void improve(Pen& pen,P pos,const Tile& t,float r,float phase){
    if(t.improvement==Fishery){
        pen.at=pos;pen.k=r/70;pen.relief=r>90;
        fishery(pen,team(t.owner),r,phase);
        pen.k=1;pen.at={};pen.relief=false;
        return;
    }
    if(!t.improvement||r<30)return;
    pen.at={pos.x,pos.y-.465f*r};pen.k=r/100;pen.relief=r>90;
    if(t.improvement!=Road)pen.oval(3,3,29,12,outline,.24f);
    switch(t.improvement){
        case Crops:terrace(pen);break;
        case Quarry:mine(pen,t.resource==DuneGold);break;
        case Sawmill:sawmill(pen);break;
        case TradingPost:tradingPost(pen,team(t.owner));break;
        case SolarFarm:solarFarm(pen,phase);break;
        case Road:
            // The atlas draws the paved junction below this milepost.
            if(r<74)break;
            pen.oval(3,19,7,2,outline,.34f);
            pen.rod(0,19,0,-10,leather,2);
            pen.shape(0xd99849,{{-10,-9},{9,-9},{14,-4},{9,1},{-10,1}},2.5f);
            pen.line(-9,-7,9,-7,light,1.5f);
            pen.oval(-6,-3.5f,1,1,outline);
            break;
    }
    pen.k=1;pen.at={};pen.relief=false;
}

struct Slot {
    int kind=0,count=0,figures=1,files=1;
    float x=0,top=0,width=0,badgeY=0,badgeH=0,height=0;
    float aspect()const{
        return kind==Infantry?.96f:kind==Worker||kind==ShieldGuard?1.02f:
               kind==Ranger||kind==Rifle||kind==Marine||kind==Engineer?1.16f:1.32f;
    }
    int rows()const{return (figures+files-1)/files;}
    void deploy(float room,float r){
        // A single standard-bearer at mid zoom, then staggered ranks. Keep
        // the size count authoritative even when more troops than models fit.
        float available=width/aspect();
        float best=std::min({room,available,188.f});
        int limit=r>=116?std::min(count,12):1;
        for(int n=2;n<=limit;++n){
            float candidate=0;
            int columns=1;
            for(int f=1;f<=std::min(n,5);++f){
                int ranks=(n+f-1)/f;
                if(ranks>4)continue;
                float fit=std::min(room/(1+.68f*(ranks-1)),available/(f+(ranks>1?.16f:0.f)));
                if(fit>candidate){columns=f;candidate=fit;}
            }
            if(candidate<38)break;
            figures=n;files=columns;best=candidate;
        }
        height=best;
        top+=(room-height*(1+.68f*(rows()-1)))/2;
    }
};
struct Deployment {
    Slot slots[Units];
    int types=0;
    Deployment(const Tile& t,P point,float r){
        for(int kind=0;kind<Units;++kind){
            int amount=troops(t,kind);
            if(amount>0)slots[types++]={kind,amount};
        }
        if(!types)return;
        if(types>4){
            // Multiple centered rows keep the silhouettes separated. At
            // low zoom omit counts before they obscure the next rank.
            const int rows=types<=8?2:types<=15?3:4;
            const int columns=(types+rows-1)/rows;
            const float high=t.pop?-.15f:t.improvement?-.30f:-.50f;
            const float pitch=((t.pop?.54f:.58f)-high)*r/rows;
            const float span=1.48f*r/columns;
            for(int i=0;i<types;++i){
                const int row=i/columns,n=std::min(columns,types-row*columns);
                auto& slot=slots[i];
                slot.x=point.x+(i%columns-.5f*(n-1))*span;
                slot.width=span;
                slot.top=point.y+high*r+row*pitch;
                slot.badgeH=pitch<25?0:std::clamp(pitch*.35f,11.f,19.f);
                slot.badgeY=slot.top+pitch-slot.badgeH*.5f-1;
                slot.deploy(std::max(1.f,pitch-slot.badgeH-1),r);
            }
            return;
        }
        float span=std::min(1.49f*r/types,.91f*r);
        float high=t.pop?(r>145?.036f:-.01f):t.improvement?-.23f:-.27f;
        for(int i=0;i<types;++i){
            auto& slot=slots[i];
            slot.width=span;
            slot.x=point.x+(i-.5f*(types-1))*span;
            slot.top=point.y+high*r;
            slot.badgeY=point.y+r*(t.pop?(r>145?.49f:.442f):types<3?.46f:.44f);
            slot.badgeH=r<74?14.f:r<159?17.f:22.f;
            slot.deploy(slot.badgeY-slot.top-slot.badgeH*.35f,r);
            if(types==1)slot.badgeY=std::min(slot.badgeY,slot.top+(1+.68f*(slot.rows()-1))*slot.height+slot.badgeH*.55f);
        }
    }
};
void drawSlot(Pen& p,IDWriteFactory* fonts,const Slot& s,const Tile& t,float time,bool selected,bool veteran,bool hovered){
    Color c=team(t.side());
    if(selected){
        float y=(s.badgeY+s.top)*.5f;
        p.oval(s.x,y,s.width*.5f,(s.badgeY-s.top)*.72f,0xffde75,.31f);
        p.rt->DrawEllipse({{s.x,y},s.width*.51f,(s.badgeY-s.top)*.72f},p.color(light),2);
    }
    for(int j=0;j<s.figures;++j){
        int row=j/s.files,file=j%s.files;
        int count=std::min(s.files,s.figures-row*s.files);
        float stagger=s.rows()>1?.08f*((row%2)?1.f:-1.f):0.f;
        float x=s.x+(file-.5f*(count-1)+stagger)*s.height*s.aspect();
        float y=s.top+s.height*(.5f+row*.68f);
        const bool wide=(!footUnit(s.kind)&&s.kind!=Worker)||s.kind==Scout;
        float shadeW=s.height*(wide?.57f:.35f);
        p.oval(x+s.height*.14f,y+s.height*.455f,shadeW*1.11f,s.height*.145f,outline,.24f);
        p.oval(x+s.height*.08f,y+s.height*.455f,shadeW,s.height*.115f,outline,.29f);
        p.oval(x,y+s.height*.455f,shadeW*.81f,s.height*.075f,outline,.50f);
        float phase=time+j*2.2f;
        float lift=wide&&s.kind!=Scout&&s.kind!=Cavalry&&s.kind!=Walker?0:s.height*.014f*std::sin(phase*2.1f);
        figure(p.rt,s.kind,t.side(),x,y+lift,s.height,phase);
    }
    float d=s.badgeH*.5f,w=std::min(s.width*.47f,d*(s.count>=10?1.44f:1.06f));
    if(w<4)return;
    // Several different units can share the same hex. Narrow badges need
    // compact digits until the next zoom step gives each formation room.
    int font=s.badgeH<13?0:s.badgeH<15?1:s.badgeH<19?2:3;
    if(s.count>=10)font=std::min(font,w<7?0:w<8?1:w<10?2:3);
    D2D1_RECT_F rect{s.x-w,s.badgeY-d,s.x+w,s.badgeY+d};
    D2D1_ROUNDED_RECT box{rect,d*.43f,d*.43f};
    // Preserve the unit count and distinguish fully moved and held groups.
    bool used=t.moved[s.kind]==s.count;
    bool holding=(t.held[s.kind]>0||(t.fortified&(1<<s.kind)))&&!readyCount(t,s.kind);
    if(used)c=0x798f95;
    else if(holding)c=sun;
    p.rt->FillRoundedRectangle(box,p.color(selected?light:outline));
    p.rt->DrawRoundedRectangle(box,p.color(selected?outline:hovered?light:c),selected?2.f:1.35f);
    if(veteran&&s.width>2*w+13)p.disc(s.x-w-3,s.badgeY-3,3.2f,sun);
    if(auto format=gallery().label(fonts,font)){
        auto number=std::to_wstring(s.count);
        p.rt->DrawText(number.c_str(),UINT32(number.size()),format,rect,p.color(selected?outline:used?0xa8b6bd:holding?sun:0xffffff));
    }
}
void strategic(Pen& pen,P point,const Tile& t,float r){
    // A formation leader and separate civilian silhouettes at atlas zoom.
    float h=t.pop?.285f*r:0.f;
    int groups=(t.army>0)+(t.workers>0)+(t.settlers>0);
    float spacing=groups==3?.55f*r:.68f*r;
    float size=std::min(r*(groups==3?.44f:groups==2?.61f:.85f),31.f);
    float x=point.x-.5f*(groups-1)*spacing;
    if(t.army){
        int kind=Infantry;
        for(int k=Scout;k<Worker;++k)if(troops(t,k)>troops(t,kind))kind=k;
        figure(pen.rt,kind,t.side(),x,point.y+h,size,0);
        x+=spacing;
    }
    if(t.workers){
        figure(pen.rt,Worker,t.side(),x,point.y+h,size,0);
        x+=spacing;
    }
    if(t.settlers)figure(pen.rt,Settler,t.side(),x,point.y+h,size,0);
}
} // namespace

void drawService(ID2D1RenderTarget* rt,int project,int side,float x,float y,float radius,int aboard){
    if((!isShip(project)&&!isAir(project))||side<0||side>=Players||radius<=0)return;
    // Land figures are indexed by unit, ships and aircraft by production project.
    figure(rt,Units+project,side,x,y,2*radius,0,aboard);
}
void drawFigure(ID2D1RenderTarget* rt,int kind,int side,float x,float y,float size,float time){
    if(kind<0||kind>=Units||side<-1||side>=Players||size<=0)return;
    figure(rt,kind,side,x,y,size,time);
}
int pickFigure(const Tile& t,const Camera& cam,int tile,float x,float y){
    if(cam.r<44||tile<0||tile>=N)return -1;
    Deployment group(t,center(cam,tile),cam.r);
    for(int i=0;i<group.types;++i){
        const auto& s=group.slots[i];
        float w=std::min(s.width*.5f,std::max(12.f,(s.files+.22f)*s.height*s.aspect()*.5f));
        float margin=group.types>4?.5f:3.f;
        if(std::abs(x-s.x)<=w&&y>=s.top-margin&&y<=s.badgeY+s.badgeH*.5f+margin)return s.kind;
    }
    return -1;
}
void drawMinis(ID2D1RenderTarget* rt,IDWriteFactory* fonts,const World& w,
               const Camera& cam,int viewer,int selection,int hover,float time,int selectedKind,const Transit* march){
    Pen pen(rt);if(!pen.brush||cam.r<1)return;
    float r=cam.r;
    float progress=march?march->progress():1.f;
    int arriving=progress<1.f?march->path.back():-1;
    for(int row=0;row<w.rows;++row)for(int col=0;col<w.cols;++col){
        int i=row*Cols+col;
        const auto& t=i==arriving?march->stationed:w.tiles[i];
        if((!t.army&&!t.workers&&!t.settlers&&!t.improvement)||!visible(w,viewer,i))continue;
        auto p=center(cam,i);
        if(p.x < -r||p.y < -r||p.x>1440+r||p.y>900+r)continue;
        improve(pen,p,t,r,time*1.8f+i*.37f);
        if(hasGeneral(w,t)){
            // Twin chevrons stay distinct from the veteran dot and team border.
            const float u=std::clamp(.095f*r,2.f,11.f),x=p.x+.44f*r,y=p.y-.44f*r;
            pen.disc(x,y,1.22f*u,outline);
            for(float h:{-.17f,.43f}){
                D2D1_POINT_2F top{x,y+(h-.42f)*u};
                for(float d:{-1.f,1.f})rt->DrawLine(top,{x+d*.68f*u,y+h*u},pen.color(sun),std::max(1.f,.26f*u));
            }
        }
        if(r<44){strategic(pen,p,t,r);continue;}
        Deployment group(t,p,r);
        for(int j=0;j<group.types;++j){
            auto& slot=group.slots[j];
            bool selected=i==selection&&slot.kind==selectedKind;
            drawSlot(pen,fonts,slot,t,time+i*.123f,selected,j==0&&t.army&&t.veteran>0,i==hover);
        }
    }
    if(arriving>=0){
        float pos=progress*float(march->path.size()-1);
        size_t step=std::min(march->path.size()-2,size_t(pos));
        auto a=center(cam,march->path[step]),b=center(cam,march->path[step+1]);
        b.x=adjacentX(w,r,a.x,b.x);
        float f=pos-float(step);
        P p{a.x+(b.x-a.x)*f,a.y+(b.y-a.y)*f};
        if(cam.period)p.x=adjacentX(w,r,cam.pivot,p.x);
        auto& col=march->moving;
        if(r<44)strategic(pen,p,col,r);
        else{
            Deployment moving(col,p,std::min(r*.78f,146.f));
            for(int j=0;j<moving.types;++j)drawSlot(pen,fonts,moving.slots[j],col,time,false,false,false);
        }
    }
}
void releaseMinis(){gallery()=Figures{};}
}
#endif
