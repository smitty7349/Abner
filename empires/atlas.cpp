#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "atlas.h"
#include <algorithm>
#include <cmath>
#include <utility>
#include <wrl/client.h>

namespace empire {
namespace {
constexpr float wide=1.732050807568877f;
using Point=D2D1_POINT_2F;
constexpr int indexOf(int col,int row){
    return col>=0&&col<Cols&&row>=0&&row<Rows ? row*Cols+col : -1;
}
// The edge numbered zero starts at the north vertex, then clockwise.
constexpr int neighbor(int i,int edge){
    constexpr int x[]={0,1,0,-1,-1,-1},y[]={-1,0,1,1,0,-1};
    return indexOf(i%Cols+x[edge]+((i/Cols)&1)*(y[edge]!=0),i/Cols+y[edge]);
}
uint32_t hash32(uint32_t a){
    a^=a>>16; a*=0x7feb352du; a^=a>>15; a*=0x846ca68bu; return a^(a>>16);
}
struct Dice {
    uint32_t state;
    int roll(int sides){state+=0x9e3779b9u;return int(hash32(state)%sides);}
    float unit(){return roll(65536)*(1.f/65536);}
    float vary(float s){return (2*unit()-1)*s;}
};
}
Point center(const Camera& cam,int i){
    return {cam.x+cam.r*wide*(i%Cols+.5f*((i/Cols)&1)),cam.y+cam.r*(1.5f*(i/Cols))};
}
int pick(const Camera& cam,float x,float y){
    if(!(cam.r>0))return -1;
    const int row=int(std::floor((y-cam.y)/(1.5f*cam.r)+.5f));
    for(int j=row-1;j<=row+1;++j){
        int col=int(std::floor((x-cam.x)/(wide*cam.r)-.5f*(j&1)+.5f));
        int i=indexOf(col,j);
        if(i<0)continue;
        Point p=center(cam,i);
        float dx=std::abs(x-p.x);
        if(2*dx<=wide*cam.r&&std::abs(y-p.y)+dx/wide<=cam.r)return i;
    }
    return -1;
}

void generate(World& w){
    // Generate broad climates first. A network of starting regions and a
    // central saddle always connects the capitals even in the wettest seed.
    Dice rng{uint32_t(w.seed)};
    bool solid[N]{},reachable[N]{};
    int height[N]{},humidity[N]{};
    for(int i=0;i<N;++i){
        height[i]=rng.roll(200)-100;
        humidity[i]=rng.roll(200)-100;
    }
    for(int i=0;i<N;++i){
        int x=i%Cols,y=i/Cols;
        int rim=std::min({x,Cols-1-x,y,Rows-1-y});
        int level=height[i]*2;
        for(int e=0;e<6;++e){
            int n=neighbor(i,e);
            if(n>=0)level+=height[n];
        }
        solid[i]=rim>0 && level+std::min(195,rim*136-218)+(w.climate==1?42:0)>0;
    }
    int nexus=indexOf(8+rng.roll(3),5+rng.roll(3));
    solid[nexus]=true;
    for(int home:starts){
        int here=home;
        while(here!=nexus){
            solid[here]=true;
            int candidates[6],count=0;
            for(int k=0;k<6;++k){
                int n=neighbor(here,k);
                if(n>=0&&distance(n,nexus)<distance(here,nexus))candidates[count++]=n;
            }
            if(!count)break;
            here=candidates[rng.roll(count)];
        }
        for(int e=0;e<6;++e)solid[neighbor(home,e)]=true;
        int out=(home%Cols<Cols/2)?-1:1;
        solid[home+2*out]=false;
    }
    int queue[N]={nexus},tail=1;
    reachable[nexus]=true;
    for(int j=0;j<tail;++j)for(int e=0;e<6;++e){
        int n=neighbor(queue[j],e);
        if(n>=0&&solid[n]&&!reachable[n]){
            queue[tail++]=n;
            reachable[n]=true;
        }
    }
    for(int i=0;i<N;++i){
        Tile& t=w.tiles[i]; t.resource=0;
        if(!reachable[i]){t.terrain=6;continue;}
        int lat=std::abs(i/Cols-Rows/2);
        int wet=humidity[i]*2,sea=0;
        for(int e=0;e<6;++e){
            int n=neighbor(i,e);
            if(n<0||!reachable[n])++sea;
            if(n>=0)wet+=humidity[n];
        }
        int choice=rng.roll(100);
        if(sea&&choice<45+7*sea)t.terrain=4;
        else if(height[i]>53)t.terrain=2;
        else if(lat*49+choice+(w.climate==2?124:0)>291)t.terrain=5;
        else if(wet<(w.climate==1?29:-168))t.terrain=3;
        else if(wet>63)t.terrain=1;
        else t.terrain=0;
        if(rng.roll(100)<29){
            int r=rng.roll(100);
            t.resource=r<36?1:r<65?2:r<85?3:4;
        }
        if(t.terrain==2&&t.resource==1)t.resource=2;
    }
    for(int home:starts){
        int out=(home%Cols<Cols/2)?-1:1;
        auto& h=w.tiles[home];
        h.terrain=0; h.resource=0;
        for(int e=0;e<6;++e)w.tiles[neighbor(home,e)].resource=0;
        w.tiles[home+out].terrain=4;
        w.tiles[home-out].terrain=0;
        w.tiles[home-out].resource=1;
        int quarry=neighbor(home,home/Cols<Rows/2?3:0);
        w.tiles[quarry].terrain=2;w.tiles[quarry].resource=2;
    }
    w.tiles[nexus].resource=4;
}

#ifndef EMPIRES_HEADLESS
namespace {
using Microsoft::WRL::ComPtr;
using Hue=unsigned;
constexpr float radius=66.f, pad=radius*1.55f;
constexpr Camera paper{pad,pad,radius};
constexpr int width=int((Cols-.5f)*wide*radius+2*pad);
constexpr int height=int((Rows-1)*1.5f*radius+2*pad);
constexpr Hue water=0x103a50, ink=0x0b202c;
constexpr Point corner[]={{0,-1},{wide/2,-.5f},{wide/2,.5f},{0,1},{-wide/2,.5f},{-wide/2,-.5f},{0,-1}};
Point operator+(Point a,Point b){return {a.x+b.x,a.y+b.y};}
Point operator*(Point a,float s){return {a.x*s,a.y*s};}
Hue mix(Hue a,Hue b,float k){
    k=std::clamp(k,0.f,1.f);
    int f=int(256*k);
    return (((a&0xff00ff)*(256-f)+(b&0xff00ff)*f)&0xff00ff00)>>8 |
           (((a&0x00ff00)*(256-f)+(b&0x00ff00)*f)&0x00ff0000)>>8;
}
float lerp(float a,float b,float t){return a+(b-a)*t;}
float noise(int x,int y,int span,uint32_t seed){
    int cx=x/span,cy=y/span;
    float u=float(x%span)/span,v=float(y%span)/span;
    u*=u*(3-2*u); v*=v*(3-2*v);
    auto sample=[&](int a,int b){return float(hash32(seed+uint32_t(a+b*65537))&65535)/32768-1;};
    return lerp(lerp(sample(cx,cy),sample(cx+1,cy),u),lerp(sample(cx,cy+1),sample(cx+1,cy+1),u),v);
}

struct Pigment {
    // Keep a unique target identity even if the window recreates its device.
    ComPtr<ID2D1RenderTarget> key;
    std::array<int,N> biomes{};
    int seed=-1;
    ComPtr<ID2D1Bitmap> plate;
    ComPtr<ID2D1PathGeometry> hex;
    ComPtr<IDWriteTextFormat> font;
};

struct Brush {
    ID2D1RenderTarget* rt;
    ComPtr<ID2D1SolidColorBrush> paint;
    ComPtr<ID2D1Factory> factory;
    Point origin{};
    float scale=1;
    explicit Brush(ID2D1RenderTarget* r):rt(r){
        r->GetFactory(&factory);
        r->CreateSolidColorBrush(D2D1::ColorF(0u),&paint);
    }
    ID2D1Brush* pen(Hue hue,float a=1){
        paint->SetColor(D2D1::ColorF(hue,a));
        return paint.Get();
    }
    Point p(float x,float y)const{return {origin.x+x*scale,origin.y+y*scale};}
    void line(float x,float y,float dx,float dy,Hue c,float s,float a=1){
        rt->DrawLine(p(x,y),p(dx,dy),pen(c,a),s*scale);
    }
    void oval(float x,float y,float rx,float ry,Hue c,float a=1){
        rt->FillEllipse({p(x,y),rx*scale,ry*scale},pen(c,a));
    }
    void rect(float x,float y,float w,float h,Hue c,float a=1){
        rt->FillRectangle({p(x,y).x,p(x,y).y,p(x+w,y+h).x,p(x+w,y+h).y},pen(c,a));
    }
    ComPtr<ID2D1PathGeometry> path(const Point* points,int count){
        ComPtr<ID2D1PathGeometry> g;
        ComPtr<ID2D1GeometrySink> sink;
        if(SUCCEEDED(factory->CreatePathGeometry(&g))&&SUCCEEDED(g->Open(&sink))){
            sink->BeginFigure(p(points[0].x,points[0].y),D2D1_FIGURE_BEGIN_FILLED);
            for(int i=1;i<count;++i)sink->AddLine(p(points[i].x,points[i].y));
            sink->EndFigure(D2D1_FIGURE_END_CLOSED);
            if(SUCCEEDED(sink->Close()))return g;
        }
        return {};
    }
    void poly(Hue c,std::initializer_list<Point> points,float a=1){
        auto g=path(points.begin(),int(points.size()));
        if(g)rt->FillGeometry(g.Get(),pen(c,a));
    }
    void label(const Pigment& cache,Point pt,const std::string& s,Hue tint){
        if(!cache.font)return;
        std::wstring name(s.begin(),s.end());
        rt->DrawText(name.c_str(),UINT32(name.size()),cache.font.Get(),
            {pt.x-76,pt.y-10,pt.x+76,pt.y+10},pen(tint));
    }
};

// Distances from the coastline, sampled once per seed. Softened bends and
// displaced shorelines keep the geographic art independent of the hex grid.
struct Relief {
    static constexpr int stride=4,nx=width/stride+2,ny=height/stride+2;
    std::vector<float> field;
    explicit Relief(const World& w):field(nx*ny){
        for(int y=0;y<ny;++y)for(int x=0;x<nx;++x){
            int i=pick(paper,float(stride*x),float(stride*y));
            field[y*nx+x]=i>=0&&w.tiles[i].terrain!=6?200.f:-200.f;
        }
        auto sweep=[&](int step){
            for(int i=step==1?0:nx*ny-1;i>=0&&i<nx*ny;i+=step){
                float& h=field[i];
                for(int d:{1,nx,nx+1,nx-1}){
                    int n=i-step*d;
                    if(n<0||n>=nx*ny||std::abs(i%nx-n%nx)>1)continue;
                    float v=h*field[n]<0?.5f:std::abs(field[n])+(d==1||d==nx?1.f:1.414f);
                    if(v<std::abs(h))h=h<0?-v:v;
                }
            }
        };
        sweep(1);sweep(-1);
        for(int d:{1,nx,1,nx}){
            auto copy=field;
            for(int i=0;i<nx*ny;++i){
                if(i%nx<3||i%nx>=nx-3||i<3*nx||i>=nx*(ny-3))continue;
                float sum=0;
                for(int j=-3;j<=3;++j)sum+=copy[i+j*d];
                field[i]=sum/7;
            }
        }
    }
    float value(int x,int y)const{
        const float* v=&field[(y/stride)*nx+x/stride];
        float u=float(x%stride)/stride;
        return stride*lerp(lerp(v[0],v[1],u),lerp(v[nx],v[nx+1],u),float(y%stride)/stride);
    }
};

std::vector<Hue> seaAndLand(const World& w){
    Relief relief(w);
    std::vector<Hue> pixels(width*height);
    constexpr Hue colorsByLand[]={0x97ac66,0x578e60,0xa19777,0xd6ad66,0xc2b679,0xabc2ba,0xc9bd83};
    const uint32_t seed=uint32_t(w.seed);
    for(int y=0;y<height;++y)for(int x=0;x<width;++x){
        float broad=noise(x,y,79,seed),n=noise(x,y,23,seed),s=noise(x,y,7,seed);
        float grit=float(hash32(uint32_t(y*width+x))&255)/128.f-1;
        float d=relief.value(x,y)+broad*4+n*4+s*2+grit*1.2f;
        Hue c;
        if(d>0){
            int i=pick(paper,x+.45f,y+.5f);
            int land=i<0?6:w.tiles[i].terrain;
            c=colorsByLand[land];
            float shimmer=broad*.18f+n*.09f+s*.06f+grit*.066f;
            c=shimmer<0?mix(c,0x224f44,-shimmer):mix(c,0xffef9c,shimmer);
            c=mix(c,0xf5d798,(14-d)*.07f);
            if(d<3)c=mix(c,0x845938,.54f);
        }else{
            c=mix(water,0x155b75,(194+d+broad*18)*.0055f);
            c=mix(c,0x1b8f96,(82+d+broad*15+n*9)*.0115f);
            c=mix(c,0x50c4b2,(37+d+n*6+s*3)*.026f);
            if(d>-1.8f)c=mix(c,0xe0fff4,.87f);
            else if(d>-8&&relief.value(std::max(x-4,0),std::max(y-5,0))>0)c=mix(c,0x163b43,.67f);
            else if(std::abs(d+12+s)<1.3f||std::abs(d+29+n)<1.2f)c=mix(c,0xe3fff3,.24f+n*.14f);
            float glint=noise(x,y*5,14,seed^53u);
            c=mix(c,0x96efdf,.026f*grit+.045f*glint+.02f*s+.024f*n+.014f);
        }
        int margin=std::min({x,y,width-1-x,height-1-y});
        if(margin<40)c=mix(water,c,margin*.025f);
        pixels[y*width+x]=0xff000000|c;
    }
    return pixels;
}


// Detail sprites use the same north-west light for hills, foliage and roofs.
void pine(Brush& b,float x,float y,float h,bool snow,float v){
    b.oval(x+h*.22f,y+h*.05f,h*.45f,h*.16f,0x112f30,.39f);
    b.line(x,y-h*.24f,x,y,0x503c2b,h*.11f);
    Hue dark=mix(0x123d3e,0x26573d,v),lit=mix(0x49845b,0xa8bf5a,v);
    if(snow)lit=0xcde4d9;
    b.poly(dark,{{x,y-h},{x+h*.3f,y-h*.18f},{x,y-h*.08f},{x-h*.3f,y-h*.18f}});
    b.poly(lit,{{x,y-h},{x-h*.03f,y-h*.38f},{x-h*.29f,y-h*.18f}});
    b.poly(mix(lit,dark,.58f),{{x,y-h},{x+h*.25f,y-h*.41f},{x-h*.04f,y-h*.31f}});
    b.poly(lit,{{x,y-h},{x-h*.22f,y-h*.42f},{x,y-h*.54f}});
}
void peak(Brush& b,float x,float y,float h,bool ice){
    Hue face=ice?0x9abac0:0x796f59;
    b.poly(0x37423e,{{x-h*.8f,y},{x+h*.56f,y-h*.26f},{x+h*1.21f,y+h*.08f},{x+h*.6f,y+h*.21f}},.45f);
    b.poly(face,{{x-h*.85f,y},{x-h*.31f,y-h*.55f},{x-h*.26f,y-h*.54f},{x,y-h},{x+h*.82f,y},{x+h*.37f,y+h*.08f}});
    b.poly(ice?0x527185:0x454b4b,{{x,y-h},{x+h*.16f,y-h*.76f},{x+h*.25f,y-h*.74f},{x+h*.48f,y-h*.4f},{x+h*.88f,y},{x+h*.3f,y+h*.11f},{x+h*.07f,y-h*.21f},{x-h*.06f,y-h*.17f}});
    b.poly(ice?0xd8e9de:0xc6b896,{{x,y-h},{x-h*.24f,y-h*.34f},{x-h*.76f,y},{x-h*.3f,y-h*.57f},{x-h*.27f,y-h*.53f}});
    b.poly(ice?0xd9efec:0xa49b7f,{{x-h*.02f,y-h*.6f},{x-h*.07f,y-h*.26f},{x-h*.38f,y-h*.01f}});
    b.poly(0xf4f2d9,{{x,y-h},{x+h*.22f,y-h*.65f},{x,y-h*.77f},{x-h*.03f,y-h*.66f},{x-h*.07f,y-h*.73f},{x-h*.24f,y-h*.56f}});
    b.poly(0xadc0bd,{{x,y-h},{x+h*.15f,y-h*.82f},{x+h*.31f,y-h*.6f},{x+h*.15f,y-h*.72f},{x+h*.14f,y-h*.67f}});
}
void landscape(Brush& b,int terrain,int resource,Dice d){
    b.scale=1;
    if(terrain==6){
        for(int i=0;i<20;++i){
            float x=d.vary(48),y=d.vary(39);
            b.line(x,y,x+d.unit()*13,y+.6f,0x9ce8da,.8f,.1f+d.unit()*.12f);
        }
        return;
    }
    // Broken contours and field grass
    for(int i=0;i<23;++i){
        float x=d.vary(44),y=d.vary(34);
        b.oval(x,y,1+d.unit()*3,.45f+d.unit(),i%3?0x31432d:0xffdf91,.2f);
        if(i%4==0)b.line(x,y,x-1,y-3,0x2c673c,1.2f,.36f);
    }
    if(terrain==3||terrain==4)for(int i=0;i<(terrain==3?7:3);++i){
        float x=d.vary(31),y=d.vary(25),m=9+d.unit()*12,h=m*.54f;
        b.poly(0x986836,{{x-m,y+h*.45f},{x,y-h},{x+m,y},{x+.65f*m,y+h*.22f}},.55f);
        b.poly(0xfbe292,{{x-m,y+h*.45f},{x-m*.6f,y-h*.6f},{x,y-h},{x+m,y},{x,y-h*.57f}},.84f);
    }
    if(terrain==2||terrain==5){
        bool iced=terrain==5;
        float x=d.vary(15),h=46+d.vary(7),y=15+d.vary(6);
        peak(b,x<0?21.f:-18.f,-2,31+d.vary(6),iced);
        peak(b,x,y,h,iced);
        peak(b,d.vary(26),27,24+d.vary(7),iced);
    }
    int trees=terrain==1?30:terrain==0?4:terrain==2||terrain==5?5:terrain==4?3:0;
    float patch=d.vary(25);
    for(int j=0;j<trees;++j){
        float y=terrain==1?(-24+67.f*j/trees):terrain==0?(-3+4.f*j):18+3.f*j;
        float x=terrain==1?d.vary(38-std::abs(y)*.13f):patch+d.vary(13);
        float pineHeight=terrain==1?18+d.vary(6):12+d.vary(4),color=d.unit();
        pine(b,x,y,pineHeight,terrain==5,color);
    }
    if(terrain==4){
        // A pair of wheeling gulls separates a beach from an inland dune.
        for(int j=0;j<2;++j){
            float x=6+j*14.f,y=-22+j*6.f;
            b.line(x-6,y-1,x,y+2,0x7b684c,2.2f);
            b.line(x-6,y-2,x,y+1,0xfffbdf,1.6f);
            b.line(x,y+2,x+5,y-2,0x7b684c,2.2f);
            b.line(x,y+1,x+5,y-3,0xfffbdf,1.6f);
        }
    }
    if(resource==1){
        b.poly(0xb89035,{{-35,-7},{-6,-12},{13,7},{-16,13}},.9f);
        for(int j=0;j<7;++j){
            float x=-34+j*4.f,y=-7-j*.69f;
            b.line(x,y,x+18,y+18,0xf8d378,2.2f);
        }
        b.poly(0xeac361,{{-14,15},{14,10},{24,20},{-4,25}});
        for(int j=0;j<3;++j){
            float x=-13+j*3.f,y=16+j*3.f;
            b.line(x,y,x+28,y-5,0xcb973c,1.6f);
        }
    }else if(resource==3){
        b.oval(-1,14,23,7,0x494531,.32f);
        b.poly(0xb19b73,{{-21,13},{-9,8},{18,11},{7,17}});
        for(int j=0;j<3;++j){
            float x=-14+j*10.f,y=13.f+(j%2),h=14+d.vary(5);
            b.rect(x,y-h,6,h,0x7f7257);
            b.rect(x,y-h,3,h,0xeee1b1);
            b.rect(x-1,y-h-2,8,2,0xffeab8);
        }
    }else if(resource==4){
        b.oval(-7,13,15,5,0x4e3048,.42f);
        for(int j=0;j<3;++j){
            float x=-17+j*8.f,h=15+d.vary(7);
            b.poly(0x594e83,{{x-5,10},{x,9-h},{x+4,4},{x+2,13},{x,14}});
            b.poly(0xd6cafa,{{x-5,10},{x,9-h},{x-1,8}});
        }
    }
}
int biome(const Tile& t){return t.terrain+8*t.resource;}

void bake(Pigment& cache,Brush& b,IDWriteFactory* fonts,const World& w){
    cache=Pigment{};
    cache.seed=w.seed;cache.key=b.rt;
    for(int i=0;i<N;++i)cache.biomes[i]=biome(w.tiles[i]);
    cache.hex=b.path(corner,6);
    if(SUCCEEDED(fonts->CreateTextFormat(L"Segoe UI",nullptr,DWRITE_FONT_WEIGHT_BOLD,
            DWRITE_FONT_STYLE_NORMAL,DWRITE_FONT_STRETCH_NORMAL,12,L"en-US",&cache.font))){
        cache.font->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
        cache.font->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        cache.font->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
    }
    auto pixels=seaAndLand(w);
    auto format=D2D1::BitmapProperties(D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_PREMULTIPLIED));
    if(FAILED(b.rt->CreateBitmap({width,height},pixels.data(),width*4,format,&cache.plate)))return;
    ComPtr<ID2D1BitmapRenderTarget> layer;
    if(FAILED(b.rt->CreateCompatibleRenderTarget(D2D1::SizeF(width,height),D2D1::SizeU(width,height),&layer)))return;
    Brush art(layer.Get());
    if(!art.paint)return;
    layer->BeginDraw();
    layer->DrawBitmap(cache.plate.Get());
    for(int i=0;i<N;++i){
        art.origin=center(paper,i);
        landscape(art,w.tiles[i].terrain,w.tiles[i].resource,{hash32(uint32_t(i)+uint32_t(w.seed)*557u)});
    }
    ComPtr<ID2D1Bitmap> merged;
    if(SUCCEEDED(layer->EndDraw())&&SUCCEEDED(layer->GetBitmap(&merged)))cache.plate=merged;
}


void deposit(Brush& b,Point at,int kind,float zoom){
    b.origin=at;b.scale=zoom;
    b.oval(.8f,1,10.9f,10.9f,0x112627,.45f);
    b.oval(0,0,10,10,0xe8d19a,.9f);
    b.oval(0,0,9.1f,9.1f,0x152f36);
    if(kind==1){
        b.line(-2,6,1,-5,0xf8bc48,1.5f);
        for(int j=0;j<3;++j){
            float x=-1.2f+j*.8f,y=4-j*3.f;
            b.poly(0xffcf63,{{x,y},{x-3.4f,y-2},{x-3.5f,y-4},{x,y-2}});
            b.poly(0xeba342,{{x,y},{x+4.3f,y-1},{x+5.4f,y-3},{x+1,y-2}});
        }
        b.poly(0xffe081,{{1,-3},{0,-5},{2,-7},{2,-4}});
    }else if(kind==2){
        b.poly(0xdf9a72,{{-6,2},{-4,-3},{2,-5},{5,-2},{6,2},{-1,5}});
        b.poly(0xffddba,{{-6,2},{-4,-3},{2,-5},{0,0}});
        b.poly(0xb05b44,{{-1,5},{0,0},{5,-2},{6,2}});
    }else if(kind==3){
        b.poly(0xf5e5b6,{{0,-6},{6,0},{0,6},{-6,0}});
        b.poly(0xa57743,{{0,-6},{6,0},{0,6}});
        b.poly(ink,{{0,-3},{3,0},{0,3},{-3,0}});
    }else{
        b.poly(0xb997ff,{{-6,0},{-4,-3},{-1,1},{1,-7},{4,-3},{1,5},{-3,5}});
        b.poly(0xefccff,{{-2,3},{1,-7},{1,-2}});
        b.poly(0x8367d7,{{0,6},{4,0},{6,-1},{5,3}});
    }
}
void tower(Brush& b,float x,float y,float widthX,float rise,Hue stone,Hue roof){
    float half=widthX*.5f;
    b.rect(x-half,y-rise,widthX,rise,stone);
    b.rect(x+.06f*widthX,y-rise,widthX*.44f,rise,mix(stone,ink,.48f));
    b.line(x-half,y,x+half,y,ink,1.3f,.7f);
    b.poly(roof,{{x+half+1,y-rise},{x+.15f*widthX,y-rise-half*.8f},{x-half-1,y-rise}});
    b.line(x-half-1,y-rise,x+half+1,y-rise,ink,1.4f);
    b.rect(x-half+1,y-rise+1,1.5f,std::min(rise-2,3.f),0x244557);
    b.rect(x+.18f*widthX,y-rise+1.5f,1.6f,std::min(rise-2,3.f),0xffeb9f);
}
// Breakaway cities keep a garrison, even after their old nation loses sight.
Hue banner(const Tile& t){return t.owner<0?0xf0e7cc:colors[t.owner];}
void town(Brush& b,Point p,const Tile& t,int era,float zoom,float time){
    b.origin=p; b.scale=zoom;
    Hue trim=banner(t),tile=mix(trim,0x194352,.42f);
    b.oval(5,7,31,15,ink,.34f);
    b.oval(0,2,27,14,0x273744);
    b.oval(0,0,26,13,0x9d8f77);
    if(t.pop>=4||t.has(Market)){
        tower(b,-22,0,10,16,0xffecbb,tile);
        tower(b,20,-5,9,10,0xcbdde4,trim);
    }
    tower(b,-12,2,13,17,0xceb993,tile);
    tower(b,10,2,14,t.pop>=6?23.f:14.f,0xe6e4d0,tile);
    tower(b,0,4,16,22,0xfaf5d5,trim);
    b.line(0,-23,0,-37,ink,1.7f);
    float flap=std::sin(time*2+p.x)*1.6f;
    b.poly(0x172b34,{{0,-38},{17,-36+flap},{13,-32},{17,-28+flap},{0,-29}});
    b.poly(trim,{{1,-37},{15,-35+flap},{11,-32},{14,-29+flap},{1,-30}});
    tower(b,-15,8,9,9,0xd2c6a2,tile);
    tower(b,-5,10,11,8,0xf2dea7,trim);
    tower(b,8,10,10,8,0xc3c7b4,tile);
    if(era>=2){
        tower(b,-19,-2,8,20,0xa49c83,0x775549);
        b.rect(-24,-34,4,29,0x635654);
        b.rect(-25,-34,6,3,0xf6d2ad);
        for(int k=0;k<3;++k){
            float age=std::fmod(.58f*time+k/3.f,1.f);
            b.oval(-22+8*age,-36-11*age,2+4*age,2+4*age,0xf0eccf,.7f*(1-age));
        }
    }
    if(era>=3){
        for(int j=0;j<2;++j){
            float x=6+j*10.f,h=25+(era-3)*5.f-j*6.f;
            b.rect(x,-h,9,h+3,0x2a4758);
            b.rect(x,-h,3,h+3,0x9bafaf);
            b.rect(x,-h,9,2,trim);
            for(int k=1;4*k<h;++k)b.rect(x+4,-h+k*4.f,4,1.7f,0xffdda5,.9f);
        }
    }
    if(t.has(Fort)){
        b.poly(0x495d64,{{-26,4},{-8,10},{10,10},{26,4},{26,12},{9,17},{-9,17},{-26,12}});
        b.line(-26,4,-8,10,0xf1dfb3,2);
        b.line(-8,10,10,10,0xf1dfb3,2);
        b.line(10,10,26,4,0xf1dfb3,2);
        for(float x:{-24.f,22.f})tower(b,x,10,8,14,0xcccbb1,tile);
        b.rect(-4,10,8,7,ink);
    }
}
void army(Brush& b,const Pigment& cache,Point p,const Tile& t,float zoom){
    b.origin=p;b.scale=zoom;
    float half=t.army>=100?15.f:11.5f;
    Hue c=banner(t);
    b.poly(ink,{{-half-1,-10},{half+1,-10},{half+1,6},{0,13},{-half-1,6}});
    b.poly(c,{{-half,-9},{half,-9},{half,5},{0,11.5f},{-half,5}});
    b.poly(ink,{{-half+1.8f,-7},{half-1.8f,-7},{half-1.8f,4},{0,9},{-half+1.8f,4}});
    if(t.veteran>0)b.poly(0xffd372,{{-7,-10},{0,-15},{7,-10}});
    b.label(cache,b.p(0,-.5f),std::to_string(t.army),0xffffff);
}
void tradeLine(Brush& b,const World& w,const Camera& cam,int s,int a,int z,float time){
    int f=capital(w,a),t=capital(w,z);
    if(f<0||t<0)return;
    bool partner=s>=0&&(w.ally(s,a)||w.ally(s,z));
    if(!partner&&(!visible(w,s,f)||!visible(w,s,t)))return;
    if(partner&&(!(w.tiles[f].seen&(1<<s))||!(w.tiles[t].seen&(1<<s))))return;
    Point p=center(cam,f),q=center(cam,t);
    float dx=q.x-p.x,dy=q.y-p.y;
    int n=std::max(1,int(std::hypot(dx,dy)/10));
    for(int i=0;i<n;++i){
        float k=(i+std::fmod(time*1.4f,1.f))/n;
        Point at={p.x+dx*k-dy*k*(1-k)*.34f,p.y+dy*k+dx*k*(1-k)*.34f};
        int tile=pick(cam,at.x,at.y);
        if(tile<0||(!partner&&!visible(w,s,tile)))continue;
        b.rt->FillEllipse({at,2.8f,2.8f},b.pen(ink,.76f));
        b.rt->FillEllipse({at,1.85f,1.85f},b.pen(0xffcd64));
    }
}

} // namespace

// Drop device resources before COM shuts down or a render target is recreated.
static Pigment& mapCache(){static Pigment value;return value;}
void releaseAtlas(){mapCache()=Pigment{};}
void drawAtlas(ID2D1RenderTarget* rt,IDWriteFactory* fonts,const World& w,
               const Camera& cam,int viewer,int selection,int hover,float time){
    Brush b(rt);
    if(!b.paint||cam.r<1)return;
    auto& cache=mapCache();
    bool stale=cache.key.Get()!=rt||cache.seed!=w.seed;
    for(int i=0;!stale&&i<N;++i)stale=cache.biomes[i]!=biome(w.tiles[i]);
    if(stale)bake(cache,b,fonts,w);
    if(!cache.hex)return;
    const float r=cam.r,scale=r/radius;
    b.rect(0,0,1440,900,water);
    float left=cam.x-pad*scale,top=cam.y-pad*scale;
    if(cache.plate)rt->DrawBitmap(cache.plate.Get(),{left,top,left+scale*width,top+scale*height});
    D2D1_MATRIX_3X2_F transform{};
    rt->GetTransform(&transform);
    auto hex=[&](Point at,float size,Hue color,float alpha,float stroke=0){
        D2D1_MATRIX_3X2_F m{transform._11*size,transform._12*size,transform._21*size,transform._22*size,
            at.x*transform._11+at.y*transform._21+transform._31,at.x*transform._12+at.y*transform._22+transform._32};
        rt->SetTransform(m);
        if(stroke>0)rt->DrawGeometry(cache.hex.Get(),b.pen(color,alpha),stroke/size);
        else rt->FillGeometry(cache.hex.Get(),b.pen(color,alpha));
        rt->SetTransform(transform);
    };
    Point pos[N];bool current[N],known[N],onScreen[N];
    for(int i=0;i<N;++i){
        const auto& t=w.tiles[i];
        current[i]=visible(w,viewer,i);
        known[i]=current[i]||(viewer>=0&&(t.seen&(1<<viewer)));
        Point p=pos[i]=center(cam,i);
        onScreen[i]=p.x>-r&&p.y>-r&&p.x<1440+r&&p.y<900+r;
        if(!onScreen[i])continue;
        if(!known[i]){
            hex(p,r+1.8f,mix(0x153745,0x20434f,float(hash32(i)%9)*.075f),1);
            continue;
        }
        if(t.terrain==6){
            Dice d{uint32_t(i)};
            for(int m=0;m<4;++m){
                float shine=std::max(0.f,std::sin(time*1.8f+d.unit()*19));
                float x=p.x+r*(d.vary(.5f)+shine*.15f),y=p.y+r*d.vary(.57f);
                b.line(x,y,x+r*(.08f+.14f*shine),y,0xb4f8e6,1.15f,.1f+shine*.31f);
            }
        }
        if(!current[i])hex(p,r,0x132737,.5f);
        else{
            if(t.owner>=0)hex(p,r,colors[t.owner],.125f);
            if(t.disaster&&t.terrain!=6){
                hex(p,r,0x9d3b27,.27f);
                for(int j=-2;j<=2;++j){
                    float dash=r*(.37f-.05f*std::abs(j));
                    b.line(p.x+(-.16f+j*.19f)*r,p.y-dash,p.x+(.16f+j*.19f)*r,p.y+dash,0xffddab,1.8f,.47f);
                }
            }
        }
    }
    for(int i=0;i<N;++i)if(onScreen[i]){
        Point p=pos[i];
        const auto& t=w.tiles[i];
        if(!known[i]){
            hex(p,r,0x83cfc9,.065f,1);
            if(i%4==0){
                b.line(p.x-2,p.y,p.x+2,p.y,0x9bcbcc,1,.22f);
                b.line(p.x,p.y-2,p.x,p.y+2,0x9bcbcc,1,.22f);
            }
        }else if(t.terrain!=6)hex(p,r,0x14352a,.3f,1);
        if(!current[i]||t.owner<0)continue;
        for(int e=0;e<6;++e){
            int n=neighbor(i,e);
            if(n>=0&&current[n]&&w.tiles[n].owner==t.owner)continue;
            bool disputed=n>=0&&current[n]&&w.tiles[n].owner>=0;
            float size=r-(disputed?2.7f:0);
            Point a=p+corner[e]*size,z=p+corner[e+1]*size;
            rt->DrawLine(a,z,b.pen(ink,.79f),5);
            rt->DrawLine(a,z,b.pen(colors[t.owner]),2.5f);
        }
    }
    for(int a=0;a<w.players;++a)for(int z=a+1;z<w.players;++z)
        if(w.links[a][z].trade)tradeLine(b,w,cam,viewer,a,z,time);
    if(hover>=0&&hover<N&&hover!=selection){
        hex(pos[hover],r-2,0xfff5cc,.16f);
        hex(pos[hover],r-2,0xfff9da,.97f,2);
    }
    if(selection>=0&&selection<N){
        Point p=pos[selection];
        hex(p,r-4,0xffd678,.17f+.06f*std::sin(time*4));
        hex(p,r-4,ink,.85f,6);
        hex(p,r-4,0xffdb75,1,3);
        for(int i=0;i<6;++i){
            Point z=p+corner[i]*(r-4);
            rt->FillEllipse({z,3.2f,3.2f},b.pen(0xfff5c0));
        }
    }
    float unit=std::clamp(scale,.89f,1.35f);
    for(int i=0;i<N;++i)if(known[i]&&onScreen[i]){
        const auto& t=w.tiles[i];
        Point p=pos[i];
        if(t.resource>0){
            deposit(b,p+Point{-.43f,-.34f}*r,t.resource,unit);
            if(!current[i])rt->FillEllipse({b.origin,unit*11,unit*11},b.pen(ink,.39f));
        }
        if(!current[i])continue;
        if(t.pop>0){
            town(b,p,t,t.owner<0?0:w.civ[t.owner].era,std::clamp(scale,.44f,1.38f),time);
            std::string name=r<38?std::to_string(t.pop):cityName(t)+"  "+std::to_string(t.pop);
            if(name.size()*6.5f+12>wide*r+10)name=std::to_string(t.pop);
            Point l=p+Point{0,.54f*r};
            float half=6+3.25f*name.size();
            rt->FillRoundedRectangle({{l.x-half,l.y-9,l.x+half,l.y+9},3,3},b.pen(ink,.94f));
            b.label(cache,l,name,banner(t));
        }
        if(t.army){
            Point a=p+Point{.43f*r,(t.pop?-.22f:.12f)*r};
            army(b,cache,a,t,unit);
        }
        if(t.damage||(t.disaster&&t.pop)){
            Point a=p+Point{-.46f*r,.1f*r};
            rt->FillEllipse({a,9,9},b.pen(0xc04422));
            rt->DrawEllipse({a,10,10},b.pen(0xffd393,.68f+.31f*std::sin(time*4)),2);
            b.label(cache,a,"!",0xffffff);
        }
    }
}
#endif
}
