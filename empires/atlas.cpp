#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "world.h"
#ifdef _WIN32
#include "atlas.h"
#include <wrl/client.h>
#endif
#include <algorithm>
#include <cmath>
#include <utility>

namespace empire {
namespace {
#ifdef _WIN32
constexpr float wide=1.732050807568877f;
using Point=D2D1_POINT_2F;
#endif
constexpr int indexOf(int col,int row){
    return col>=0&&col<Cols&&row>=0&&row<Rows ? row*Cols+col : -1;
}
// The edge numbered zero starts at the north vertex, then clockwise.
int neighbor(const World& w,int i,int edge){
    constexpr int x[]={0,1,0,-1,-1,-1},y[]={-1,0,1,1,0,-1};
    return w.index(i%Cols+x[edge]+((i/Cols)&1)*(y[edge]!=0),i/Cols+y[edge]);
}
uint32_t hash32(uint32_t a){
    a^=a>>16; a*=0x7feb352du; a^=a>>15; a*=0x846ca68bu; return a^(a>>16);
}
float lerp(float a,float b,float t){return a+(b-a)*t;}
float noise(int x,int y,int span,uint32_t seed,int period=0){
    int cx=x/span,cy=y/span;
    float u=float(x%span)/span,v=float(y%span)/span;
    u*=u*(3-2*u); v*=v*(3-2*v);
    auto sample=[&](int a,int b){
        if(period)a%=period/span;
        return float(hash32(seed+uint32_t(a+b*65537))&65535)/32768-1;
    };
    return lerp(lerp(sample(cx,cy),sample(cx+1,cy),u),lerp(sample(cx,cy+1),sample(cx+1,cy+1),u),v);
}
struct Dice {
    uint32_t state;
    int roll(int sides){state+=0x9e3779b9u;return int(hash32(state)%sides);}
    float unit(){return roll(65536)*(1.f/65536);}
    float vary(float s){return (2*unit()-1)*s;}
};

// Reserve four separated starting regions before carving their paths to the
// interior and inlets to the sea. Shuffle all four even with two players, so
// picking a nation never selects a location, coastline or neighboring rival.
void placeCapitals(World& w){
    Dice sites{uint32_t(w.seed)^0x6915b323u};
    // The polar strait can meander six hexes either side of its meridian.
    const int edge=w.wraps()?w.cols/8+8:std::max(2,w.cols/10);
    const int pole=std::max(2,w.rows/7);
    const int innerX=w.cols/2-std::max(3,w.rows/4);
    const int innerY=w.rows/2-std::max(3,pole);
    for(int n=0;n<Players;++n){
        const int x=edge+sites.roll(innerX-edge+1);
        const int y=pole+sites.roll(innerY-pole+1);
        w.origins[n]=w.index(n&1?w.cols-1-x:x,n&2?w.rows-1-y:y);
    }
    for(int n=Players;n>1;--n)std::swap(w.origins[n-1],w.origins[sites.roll(n)]);
}

// Use an independent stream after placing the starting regions. The same
// world seed keeps its terrain, grain, iron and other existing resources.
void desertSites(World& w){
    Dice dice{uint32_t(w.seed)^0x56d2b1a9u};
    std::vector<int> sites;
    for(int i=0;i<N;++i){
        const auto& t=w.tiles[i];
        if(!w.inside(i)||t.terrain!=3||t.resource)continue;
        bool starting=false;
        for(int side=0;side<Players;++side)starting|=w.distance(i,w.home(side))<=1;
        if(!starting)sites.push_back(i);
    }
    const int count=int(sites.size());
    for(int n=count;n>1;--n)std::swap(sites[n-1],sites[dice.roll(n)]);
    const int target=std::max(1,(count*15+50)/100)*2;
    int placed=0,first=dice.roll(2);
    // Leave space between discoveries where possible. On a tiny patch,
    // let two neighboring dunes hold the only gold and oasis on the map.
    for(int pass=0;pass<2;++pass)for(int i:sites){
        if(placed>=target)return;
        if(w.tiles[i].resource)continue;
        if(pass==0){
            bool adjacent=false;
            for(int e=0;e<6;++e){
                int n=neighbor(w,i,e);
                if(n>=0&&w.tiles[n].resource>=DuneGold)adjacent=true;
            }
            if(adjacent)continue;
        }
        w.tiles[i].resource=(placed+first)%2?DuneGold:DuneOasis;
        ++placed;
    }
}
}
#ifdef _WIN32
float adjacentX(const World& w,float r,float from,float to){
    if(!w.wraps())return to;
    float span=r*wide*w.cols;
    return to+std::round((from-to)/span)*span;
}
Point center(const Camera& cam,int i){
    float x=cam.x+cam.r*wide*(i%Cols+.5f*((i/Cols)&1));
    if(cam.period){
        float span=cam.period*wide*cam.r;
        x+=std::round((cam.pivot-x)/span)*span;
    }
    return {x,cam.y+cam.r*(1.5f*(i/Cols))};
}
int pick(const Camera& cam,float x,float y){
    if(!(cam.r>0))return -1;
    const int row=int(std::floor((y-cam.y)/(1.5f*cam.r)+.5f));
    for(int j=row-1;j<=row+1;++j){
        int col=int(std::floor((x-cam.x)/(wide*cam.r)-.5f*(j&1)+.5f));
        int i=indexOf(cam.period?(col%cam.period+cam.period)%cam.period:col,j);
        if(i<0)continue;
        Point p={cam.x+wide*cam.r*(col+.5f*(j&1)),cam.y+1.5f*cam.r*j};
        float dx=std::abs(x-p.x);
        if(2*dx<=wide*cam.r&&std::abs(y-p.y)+dx/wide<=cam.r)return i;
    }
    return -1;
}

#endif

void generate(World& w){
    // Generate broad climates first. A network of starting regions and a
    // central saddle always connects the capitals even in the wettest seed.
    if(w.uncharted)placeCapitals(w);
    Dice rng{uint32_t(w.seed)};
    bool solid[N]{},reachable[N]{};
    int height[N]{},humidity[N]{};
    // Skip stride padding in the RNG stream so Classic worlds reproduce 1.0.
    const bool expanded=w.cols>widths[0];
    const int period=w.wraps()?w.cols:0;
    std::vector<int> elevation(period?w.endIndex():0);
    int totalElevation=0;
    for(int i=0;i<N;++i)if(w.inside(i)){
        height[i]=rng.roll(200)-100;
        humidity[i]=rng.roll(200)-100;
    }
    for(int i=0;i<N;++i)if(w.inside(i)){
        int x=i%Cols,y=i/Cols;
        int rim=std::min(y,w.rows-1-y);
        if(!period)rim=std::min({rim,x,w.cols-1-x});
        int level=height[i]*2;
        for(int e=0;e<6;++e){
            int n=neighbor(w,i,e);
            if(n>=0)level+=height[n];
        }
        // Grand and Epic share elevation samples on either side of the date line.
        // Broad regions are broken up by a finer layer of coves and headlands.
        if(period){
            elevation[i]=level/2+int(390*noise(x,y,12,w.seed^0x715fu,period)
                                    +185*noise(x,y,4,w.seed^0x1237u,period))
                                    +std::min(195,rim*136-218);
            totalElevation+=elevation[i];
            continue;
        }
        if(expanded)level+=int(330*noise(x,y,5,w.seed^0x715fu))-50;
        solid[i]=rim>0 && level+std::min(195,rim*136-218)+(w.climate==1?42:0)>0;
    }
    if(period){
        // Adjust sea level to the seed rather than stranding the capitals
        // on narrow causeways. Leave room to expand around all four seats.
        int seaLevel=totalElevation/(w.cols*w.rows)-5-(w.climate==1?38:0);
        for(int y=1;y<w.rows-1;++y)for(int i=y*Cols;i<y*Cols+w.cols;++i){
            int d=6;
            for(int side=0;side<Players;++side)d=std::min(d,w.distance(i,w.home(side)));
            solid[i]=d<=2||elevation[i]+(6-d)*85>seaLevel;
        }
    }
    int nexus=indexOf(w.cols/2-1+rng.roll(3),w.rows/2-1+rng.roll(3));
    auto connect=[&](int here,int goal){
        solid[goal]=true;
        while(here!=goal){
            solid[here]=true;
            if(period&&rng.roll(4))for(int e=0;e<6;++e){
                int n=neighbor(w,here,e);
                if(n>=0)solid[n]=true;
            }
            int candidates[6],count=0;
            for(int k=0;k<6;++k){
                int n=neighbor(w,here,k);
                if(n<0)continue;
                // Keep new land links between their two latitudes. A detour
                // toward a pole can be cut off by a later starting inlet.
                if(w.uncharted&&(n/Cols<std::min(here/Cols,goal/Cols)||
                                 n/Cols>std::max(here/Cols,goal/Cols)))continue;
                if(w.distance(n,goal)<w.distance(here,goal))candidates[count++]=n;
            }
            if(!count)break;
            here=candidates[rng.roll(count)];
        }
    };
    for(int side=0;side<Players;++side){
        int home=w.home(side);
        connect(home,nexus);
        for(int e=0;e<6;++e)solid[neighbor(w,home,e)]=true;
        int out=(home%Cols<w.cols/2)?-1:1;
        if(!period)for(int x=home%Cols+2*out;x>0&&x<w.cols-1;x+=out)solid[indexOf(x,home/Cols)]=false;
        // No seat on a large world can be boxed in behind one narrow pass.
        if(expanded)for(int k:{2,3}){
            solid[home-k*out]=true;
            solid[home+k*Cols*(home/Cols<w.rows/2?1:-1)]=true;
        }
    }
    if(period){
        // One flank extends across the date line. On the opposite flank
        // a strait joins both polar seas, so ships can circle the world.
        int head=w.home(rng.roll(Players));
        int lat=w.rows/2+rng.roll(w.rows/5)-w.rows/10;
        connect(head+3*Cols*(head/Cols<lat?1:-1),w.index(0,lat));
        solid[w.index(-1,lat)]=true;
        int meridian=head%Cols<w.cols/2?7*w.cols/8:w.cols/8;
        int x=meridian;
        for(int y=0;y<w.rows;++y){
            x=std::clamp(x+rng.roll(3)-1,meridian-3,meridian+3);
            int r=1+rng.roll(3);
            for(int k=-r;k<=r;++k)solid[w.index(x+k,y)]=false;
        }
        // Carve an inlet from the coast just outside each starting ring.
        for(int side=0;side<Players;++side){
            int home=w.home(side),out=home%Cols<w.cols/2?-1:1;
            int pole=home/Cols<w.rows/2?-1:1;
            int offset=2;
            for(int y=home/Cols;y>=0&&y<w.rows;y+=pole){
                int r=1+rng.roll(2);
                for(int k=std::max(2,offset-r);k<=offset+r;++k)
                    solid[w.index(home%Cols+k*out,y)]=false;
                offset=std::clamp(offset+rng.roll(3)-1,2,6);
            }
        }
    }
    // Keep a single walkable continent. On round worlds convert enclosed
    // lakes into valleys so no new port can strand a fleet.
    int queue[N];
    auto flood=[&](int first,const bool* mask,bool* visited,bool land){
        int tail=1;
        queue[0]=first;
        visited[first]=true;
        for(int j=0;j<tail;++j)for(int e=0;e<6;++e){
            int n=neighbor(w,queue[j],e);
            if(n>=0&&mask[n]==land&&!visited[n]){
                queue[tail++]=n;
                visited[n]=true;
            }
        }
    };
    flood(nexus,solid,reachable,true);
    if(period){
        std::fill_n(solid,N,false);
        flood(0,reachable,solid,false);
        for(int i=0;i<N;++i)reachable[i]=w.inside(i)&&!solid[i];
    }
    for(int i=0;i<N;++i){
        Tile& t=w.tiles[i]; t.resource=0;
        if(!reachable[i]){t.terrain=6;continue;}
        int latitude=std::abs(i/Cols-w.rows/2)*294/(w.rows/2);
        int wet=humidity[i]*2,sea=0;
        for(int e=0;e<6;++e){
            int n=neighbor(w,i,e);
            if(n<0||!reachable[n])++sea;
            if(n>=0)wet+=humidity[n];
        }
        int choice=rng.roll(100);
        int ridge=height[i];
        if(expanded){
            ridge+=int(44*noise(i%Cols,i/Cols,4,w.seed^0x8723u,period));
            wet+=int(156*noise(i%Cols,i/Cols,6,w.seed^0x65d1u,period));
        }
        if(sea&&choice<45+7*sea)t.terrain=4;
        else if(ridge>53)t.terrain=2;
        else if(latitude+choice+(w.climate==2?124:0)>291)t.terrain=5;
        else if(wet<(w.climate==1?29:-168))t.terrain=3;
        else if(wet>63)t.terrain=1;
        else t.terrain=0;
        if(rng.roll(100)<29){
            int r=rng.roll(100);
            t.resource=r<36?1:r<65?2:r<85?3:4;
        }
        if(t.terrain==2&&t.resource==1)t.resource=2;
    }
    for(int side=0;side<Players;++side){
        int home=w.home(side),out=(home%Cols<w.cols/2)?-1:1;
        auto& h=w.tiles[home];
        h.terrain=0; h.resource=0;
        for(int e=0;e<6;++e)w.tiles[neighbor(w,home,e)].resource=0;
        w.tiles[home+out].terrain=4;
        w.tiles[home-out].terrain=0;
        w.tiles[home-out].resource=1;
        int quarry=neighbor(w,home,home/Cols<w.rows/2?3:0);
        w.tiles[quarry].terrain=2;w.tiles[quarry].resource=2;
    }
    w.tiles[nexus].resource=4;
    desertSites(w);
}

#ifndef EMPIRES_HEADLESS
namespace {
using Microsoft::WRL::ComPtr;
using Hue=unsigned;
constexpr float radius=66.f;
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

struct Pigment {
    // Keep a unique target identity even if the window recreates its device.
    ComPtr<ID2D1RenderTarget> key;
    std::array<int,N> biomes{};
    int seed=-1,cols=0,rows=0;
    Camera paper;
    ComPtr<ID2D1Bitmap> plate,details;
    ComPtr<ID2D1PathGeometry> hex,shield;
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
    static constexpr int stride=4;
    int nx,ny;
    std::vector<float> field;
    Relief(const World& w,const Camera& paper,int width,int height)
        :nx(width/stride+2),ny(height/stride+2),field(nx*ny){
        for(int y=0;y<ny;++y)for(int x=0;x<nx;++x){
            int i=pick(paper,float(stride*x),float(stride*y));
            field[y*nx+x]=w.inside(i)&&w.tiles[i].terrain!=6?200.f:-200.f;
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

std::vector<Hue> seaAndLand(const World& w,const Camera& paper,int width,int height){
    Relief relief(w,paper,width,height);
    std::vector<Hue> pixels(width*height);
    const float toWorld=radius/paper.r;
    constexpr Hue colorsByLand[]={0x97ac66,0x578e60,0xa19777,0xd6ad66,0xc2b679,0xabc2ba,0xc9bd83};
    const uint32_t seed=uint32_t(w.seed);
    for(int y=0;y<height;++y)for(int x=0;x<width;++x){
        float broad=noise(x,y,79,seed),n=noise(x,y,23,seed),s=noise(x,y,7,seed);
        float grit=float(hash32(uint32_t(y*width+x))&255)/128.f-1;
        float d=relief.value(x,y)*toWorld+broad*4+n*4+s*2+grit*1.2f;
        Hue c;
        if(d>0){
            int i=pick(paper,x+.45f,y+.5f);
            int land=w.inside(i)?w.tiles[i].terrain:6;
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
        int margin=w.wraps()?std::min(y,height-1-y):std::min({x,y,width-1-x,height-1-y});
        if(margin<40)c=mix(water,c,margin*.025f);
        pixels[y*width+x]=0xff000000|c;
    }
    return pixels;
}


// Detail sprites use the same north-west light for hills, foliage and roofs.
void pine(Brush& b,float x,float y,float h,bool snow,float v){
    if(b.scale>1.45f){
        b.poly(0x15352e,{{x-.12f*h,y},{x+.72f*h,y+.3f*h},{x+.56f*h,y+.06f*h},{x+.08f*h,y-.12f*h}},.36f);
    }
    b.oval(x+h*.22f,y+h*.05f,h*.45f,h*.16f,0x112f30,.39f);
    b.line(x,y-h*.24f,x,y,0x503c2b,h*.11f);
    Hue dark=mix(0x123d3e,0x26573d,v),lit=mix(0x49845b,0xa8bf5a,v);
    if(snow)lit=0xcde4d9;
    b.poly(dark,{{x,y-h},{x+h*.3f,y-h*.18f},{x,y-h*.08f},{x-h*.3f,y-h*.18f}});
    b.poly(lit,{{x,y-h},{x-h*.03f,y-h*.38f},{x-h*.29f,y-h*.18f}});
    b.poly(mix(lit,dark,.58f),{{x,y-h},{x+h*.25f,y-h*.41f},{x-h*.04f,y-h*.31f}});
    b.poly(lit,{{x,y-h},{x-h*.22f,y-h*.42f},{x,y-h*.54f}});
    if(b.scale>1.45f){
        b.line(x-h*.27f,y-h*.2f,x-h*.08f,y-h*.7f,0xecffc9,.23f,.65f);
        b.line(x-h*.2f,y-h*.43f,x,y-h*.54f,dark,.33f,.66f);
        b.line(x,y-h*.54f,x+h*.16f,y-h*.44f,dark,.42f,.77f);
    }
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
    if(b.scale>1.45f){
        b.poly(ice?0x8eb2be:0x998c73,{{x+h*.12f,y-h*.48f},{x+h*.31f,y-h*.45f},{x+h*.6f,y-h*.04f},{x+h*.3f,y-h*.18f}},.55f);
        b.poly(ice?0xdfece7:0xcdbd9b,{{x-h*.21f,y-h*.21f},{x-h*.29f,y-h*.24f},{x-h*.45f,y-h*.02f},{x-h*.28f,y-h*.14f}},.72f);
        b.line(x-h*.34f,y-h*.52f,x-h*.8f,y-h*.03f,0xfffbdf,.48f,.61f);
        b.line(x-h*.21f,y-h*.48f,x,y-h,0xfffbdf,.55f,.68f);
    }
}
void groundDetail(Brush& b,int terrain,Dice d){
    // Repeated fine marks break up the enlarged base texture at field scale.
    float alpha=std::min(1.f,(b.scale-1.45f)*.68f);
    if(alpha<=0)return;
    for(int j=0;j<112;++j){
        float y=d.vary(58),x=d.vary(std::min(53.f,(62-std::abs(y))*wide));
        if(terrain==6){
            b.line(x,y,x+d.unit()*5,y-.18f,0xd3fff1,.23f,alpha*d.unit()*.48f);
        }else if(terrain<2&&j%5==0){
            b.line(x,y,x+1.3f,y-1.2f,0x24573f,.3f,alpha*.66f);
            b.line(x,y,x-.5f,y-1.8f,0x24573f,.32f,alpha*.74f);
            b.line(x-.32f,y,x-.82f,y-1.74f,0xfff7b8,.28f,alpha*.82f);
        }else{
            float length=.32f+d.unit();
            b.oval(x,y,length,.25f,0x25443a,alpha*.38f);
            b.line(x-length,y-.33f,x+length*.14f,y-.33f,0xfff3ce,.34f,alpha*.67f);
        }
    }
}
void landscape(Brush& b,int terrain,Dice d){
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
}
void goldSeam(Brush& b,Dice d){
    b.oval(1,13,26,8,0x6b4630,.45f);
    b.poly(0x534046,{{-27,11},{-21,-1},{-5,-9},{12,-6},{25,10},{12,17},{-13,17}});
    b.poly(0x886348,{{-27,11},{-21,-1},{-5,-9},{12,-6},{0,1},{-1,12}});
    b.poly(0xffb625,{{-20,13},{-10,5},{0,7},{5,0},{15,-1},{9,4},{2,10},{-10,8}});
    auto nugget=[&](float x,float y,float s){
        b.poly(0x794121,{{x-1.2f*s,y},{x-.6f*s,y-s},{x+.6f*s,y-s},{x+s,y},{x+.3f*s,y+.5f*s},{x-s,y+.5f*s}});
        b.poly(0xffba09,{{x-s,y},{x-.5f*s,y-.9f*s},{x+.5f*s,y-.9f*s},{x+s,y},{x,y+.34f*s}});
        b.poly(0xfff690,{{x-s,y},{x-.5f*s,y-.9f*s},{x+.5f*s,y-.9f*s},{x,y-.2f*s}});
    };
    nugget(-12,2,6+d.unit()*2);nugget(0,-3,8);nugget(15,10,6);
    nugget(3,14,4);nugget(-19,11,3);nugget(22,15,3);
    b.poly(0xffffe8,{{-2,-17},{-1,-11},{4,-10},{-1,-9},{-2,-4},{-3,-9},{-8,-10},{-3,-11}});
}
void oasis(Brush& b,Dice d){
    b.oval(0,10,31,14,0xaf8539);
    b.oval(-1,9,30,14,0x729546);
    b.oval(13,6,21,10,0x71963a);
    b.oval(-3,10,25,11,0xf4dc83);
    b.oval(-3,10,23,10,0x56d4c0);
    b.oval(-4,9,19,8,0x218f9c);
    b.oval(9,6,14,5,0x218f9c);
    b.line(-15,9,-4,9,0xaefafa,1.2f);
    b.line(-10,12,-3,12,0xf6faca,.9f);
    b.line(3,7,12,7,0xc2f7e4,1.1f);
    auto palm=[&](float x,float y,float h){
        b.oval(x+3,y,7,2,ink,.32f);
        float top=y-h;
        b.poly(0x734422,{{x-2,y},{x-4,top+8},{x,top-2},{x-1,top+8},{x+2,y}});
        b.line(x-1,y,x-3,top+8,0xe9b448,1);
        for(float dir:{-1.f,1.f}){
            b.poly(0x24553c,{{x,top},{x+dir*8,top-2},{x+dir*11,top+8},{x+dir*6,top+4},{x,top+2}});
            b.poly(0x4c8b38,{{x,top+1},{x+dir*6,top-6},{x+dir*14,top+1},{x+dir*6,top-1}});
            b.line(x,top,x+dir*6,top-5,0xb2c64d,1.5f);
        }
    };
    palm(-20,5,12+d.unit()*3);palm(19,3,19+d.unit()*4);
}
void features(Brush& b,int resource,Dice d){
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
    }else if(resource==DuneGold)goldSeam(b,d);
    else if(resource==DuneOasis)oasis(b,d);
}
// Cache only reusable scenery at atlas zoom. Detail zoom redraws the same
// silhouettes from vector paths, so trees and rocks stay sharp up close.
constexpr int cell=168, motifs=DuneOasis+6, variations=8;
void motif(Brush& b,int id,int variation){
    Dice dice{hash32(uint32_t(id*variations+variation))};
    if(id<=6)landscape(b,id,dice);
    else features(b,id==7?1:id-5,dice);
}
void scenery(Pigment& cache,Brush& b){
    ComPtr<ID2D1BitmapRenderTarget> layer;
    constexpr UINT x=cell*motifs,y=cell*variations;
    if(FAILED(b.rt->CreateCompatibleRenderTarget(D2D1::SizeF(x,y),D2D1::SizeU(x,y),&layer)))return;
    Brush art(layer.Get());
    if(!art.paint)return;
    layer->BeginDraw();
    layer->Clear(D2D1::ColorF(0u,0.f));
    for(int j=0;j<variations;++j)for(int i=0;i<motifs;++i){
        art.origin={(i+.5f)*cell,(j+.5f)*cell};
        motif(art,i,j);
    }
    if(SUCCEEDED(layer->EndDraw()))layer->GetBitmap(&cache.details);
}
void surface(Brush& b,const Pigment& cache,Point p,const Tile& t,int i,float r){
    const int variation=hash32(uint32_t(i)+uint32_t(cache.seed)*557u)%variations;
    if(r>94.f){
        b.scale=r/radius;b.origin=p;
        groundDetail(b,t.terrain,{hash32(i+uint32_t(cache.seed))});
        b.scale=1;b.origin={};
    }
    auto draw=[&](int id){
        if(r>94.f||!cache.details){
            b.scale=r/radius;b.origin=p;
            motif(b,id,variation);
            b.origin={};b.scale=1;
        }else{
            float h=cell*.5f*r/radius,u=float(id*cell),v=float(variation*cell);
            b.rt->DrawBitmap(cache.details.Get(),{p.x-h,p.y-h,p.x+h,p.y+h},1,
                D2D1_BITMAP_INTERPOLATION_MODE_LINEAR,D2D1::RectF(u,v,u+cell,v+cell));
        }
    };
    draw(t.terrain);
    if(t.resource==1)draw(7);
    else if(t.resource>=3&&t.resource<=DuneOasis)draw(t.resource+5);
}
void bake(Pigment& cache,Brush& b,IDWriteFactory* fonts,const World& w){
    if(cache.key.Get()!=b.rt){
        cache=Pigment{};
        cache.key=b.rt;
        cache.hex=b.path(corner,6);
        constexpr Point rim[]={{0,-1},{1,-.72f},{.91f,.26f},{.63f,.76f},{0,1.22f},{-.63f,.76f},{-.91f,.26f},{-1,-.72f}};
        cache.shield=b.path(rim,8);
        if(SUCCEEDED(fonts->CreateTextFormat(L"Segoe UI",nullptr,DWRITE_FONT_WEIGHT_BOLD,
                DWRITE_FONT_STYLE_NORMAL,DWRITE_FONT_STRETCH_NORMAL,12,L"en-US",&cache.font))){
            cache.font->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
            cache.font->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            cache.font->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
        }
        scenery(cache,b);
    }
    cache.seed=w.seed;cache.cols=w.cols;cache.rows=w.rows;
    for(int i=0;i<N;++i)cache.biomes[i]=w.tiles[i].terrain;
    // A bounded seafloor/shore texture, independent of changing resources,
    // avoids allocating a full high-resolution rendering of the vast world.
    float span=std::min(3200.f,float(b.rt->GetMaximumBitmapSize()));
    // Bake a collar of repeated terrain so coast smoothing crosses the date line.
    float margin=w.wraps()?3.5f:1.55f;
    float r=std::min(radius,span/((w.cols-.5f)*wide+2*margin));
    const int periodPixels=int(std::floor(w.cols*wide*r));
    if(w.wraps())r=periodPixels/(w.cols*wide);
    cache.paper={margin*r,1.55f*r,r,w.wraps()?w.cols:0};
    UINT width=UINT((w.cols-.5f)*wide*r+2*cache.paper.x);
    UINT height=UINT((w.rows-1)*1.5f*r+2*cache.paper.y);
    auto pixels=seaAndLand(w,cache.paper,width,height);
    if(w.wraps()){
        // Relief and grain are sampled in bitmap coordinates. Blend the two
        // copies of the collar so they match even at maximum magnification.
        int overlap=int(width)-periodPixels;
        for(UINT y=0;y<height;++y)for(int x=0;x<overlap;++x){
            float k=float(x)/(overlap-1);
            auto& a=pixels[y*width+x];
            auto& z=pixels[y*width+x+periodPixels];
            a=z=0xff000000|mix(z,a,k*k*(3-2*k));
        }
    }
    auto format=D2D1::BitmapProperties(D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_PREMULTIPLIED));
    cache.plate.Reset();
    b.rt->CreateBitmap({width,height},pixels.data(),width*4,format,&cache.plate);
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
    }else if(kind==DuneGold){
        for(Point p:{Point{0,-4},Point{-3,1},Point{3,1}}){
            float x=p.x,y=p.y;
            b.poly(0xffbc16,{{x-2,y},{x+2,y},{x+3,y+3.5f},{x-3,y+3.5f}});
            b.line(x-2,y,x+2,y,0xfff8ab,1.5f);
        }
    }else if(kind==DuneOasis){
        b.poly(0x45e2df,{{-4.5f,1},{0,-7},{4.5f,1}});
        b.oval(0,1.5f,4.5f,4.5f,0x45e2df);
        b.oval(-1.6f,.6f,1.2f,1.9f,0xe1ffea);
    }else{
        b.poly(0xb997ff,{{-6,0},{-4,-3},{-1,1},{1,-7},{4,-3},{1,5},{-3,5}});
        b.poly(0xefccff,{{-2,3},{1,-7},{1,-2}});
        b.poly(0x8367d7,{{0,6},{4,0},{6,-1},{5,3}});
    }
}
void tower(Brush& b,float x,float y,float widthX,float rise,Hue stone,Hue roof){
    float half=widthX*.5f,l=x-half,r=x+half,top=y-rise;
    float spine=x+.15f*widthX,ridge=top-half*1.05f;
    b.rect(l-.58f,top,widthX+1.16f,rise+.6f,ink);
    b.rect(l,top,widthX,rise,stone);
    b.rect(spine,top,r-spine,rise,mix(stone,ink,.48f));
    b.rect(l,top,widthX,1.5f,ink,.3f);
    b.poly(ink,{{r+1.75f,top+.65f},{spine,ridge-1},{l-1.75f,top+.65f}});
    b.poly(roof,{{r+.6f,top},{spine,ridge},{l-.6f,top}});
    b.poly(mix(roof,ink,.48f),{{r+.6f,top},{spine,ridge},{spine-1,top}});
    b.line(l-.5f,top,spine,ridge,0xfff6d9,.42f,.8f);
    b.line(l-1,top,r+1,top,ink,.82f);
    b.rect(l+1,top+1.6f,1.5f,std::min(rise-2,3.f),0x244557);
    b.rect(spine+.35f,top+1.7f,1.6f,std::min(rise-2,3.f),0xffeb9f);
    if(b.scale<1.3f)return;
    b.line(l+.2f,top+.5f,l+.2f,y,0xfffce6,.38f);
    b.line(l,y-.65f,r,y-.65f,ink,.88f,.64f);
    for(float floor=top+5.8f;floor<y-2;floor+=4.6f){
        b.rect(l,floor-.82f,widthX,.68f,ink,.36f);
        b.rect(l+1.1f,floor,1.4f,2,0x385664);
        b.rect(spine+.36f,floor,1.5f,2,0xffda7e);
        b.rect(spine-2.5f,floor,1.25f,2,0x385664);
    }
    float door=l+half*.7f;
    b.oval(door,y-2.35f,1.1f,1.23f,ink);
    b.rect(door-1.1f,y-2.35f,2.2f,2.35f,ink);
    b.rect(door-.74f,y-2.25f,1.48f,2.1f,0x93633d);
    b.line(door,y-2.24f,door,y-.15f,ink,.25f);
    b.line(l+.3f,y-.15f,spine,y-.15f,0xffedbe,.28f);
    for(int j=1;j<=3;++j){
        float t=j*.23f,dx=(r+.6f-spine)*t;
        b.line(spine-(spine-l)*t,ridge+(top-ridge)*t,spine+dx,ridge+(top-ridge)*t,ink,.23f,.46f);
    }
}
// Breakaway cities keep a garrison, even after their old nation loses sight.
Hue banner(const Tile& t){return t.owner<0?0xf0e7cc:colors[t.owner];}
void town(Brush& b,Point p,const Tile& t,int era,float zoom,float time){
    b.origin=p; b.scale=zoom;
    Hue trim=banner(t),tile=mix(trim,0x194352,.42f);
    if(zoom<.45f){
        b.oval(0,0,29,13,ink);
        b.rect(-19,-18,38,23,0xfff0bf);
        b.rect(-7,-33,14,39,trim);
        b.rect(-5,-9,10,17,ink);
        return;
    }
    b.oval(5,7,31,15,ink,.34f);
    b.oval(0,2,27,14,0x273744);
    b.oval(0,0,26,13,0x9d8f77);
    if(zoom>1.3f){
        b.oval(0,0,26,13,0xf5e1af);
        b.oval(0,0,25,12,0x9d8f77);
        for(int j=-5;j<=5;++j){
            float y0=2.f*j,extent=std::sqrt(1-y0*y0/144)*24;
            b.line(-extent,y0,extent,y0,0xf2cf95,.23f);
        }
        for(int j=0;j<22;++j){
            float x0=26*std::cos(j*3.14159f/21),y0=13*std::sin(j*3.14159f/21);
            b.line(x0,y0,x0,y0+2.5f,0x81918b,.28f);
        }
    }
    if(t.pop>=4||t.has(Market)){
        tower(b,-22,0,10,16,0xffecbb,tile);
        tower(b,20,-5,9,10,0xcbdde4,trim);
    }
    tower(b,-12,2,13,17,0xceb993,tile);
    tower(b,10,2,14,t.pop>=6?23.f:14.f,0xe6e4d0,tile);
    tower(b,0,4,16,22,0xfaf5d5,trim);
    b.line(0,-24,0,-39,ink,1.7f);
    float flap=std::sin(time*2+t.name)*1.6f;
    b.poly(0x172b34,{{0,-40},{17,-38+flap},{13,-34},{17,-30+flap},{0,-31}});
    b.poly(trim,{{1,-39},{15,-37+flap},{11,-34},{14,-31+flap},{1,-32}});
    if(zoom>1.3f){
        b.line(-.38f,-26,-.38f,-39,0xffdb75,.58f);
        b.oval(0,-40,1.4f,1.4f,ink);
        b.oval(0,-40,1.04f,1.04f,0xffdc83);
        b.poly(0xffffff,{{2,-35.4f},{4.5f,-38},{7,-35.4f},{4.5f,-33}});
        b.poly(tile,{{3.5f,-35.4f},{4.5f,-36.5f},{5.5f,-35.4f},{4.5f,-34.4f}});
    }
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
            float x=7+j*10.f,h=25+(era-3)*3.f-j*6.f;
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
        // A tower pair per upgrade and a lit panel for each intact layer.
        int tier=wallTier(t);
        for(int j=1;j<tier;++j)for(int sign:{-1,1}){
            float x=sign*(17.f-7.f*(j-1));
            tower(b,x,14,6,j==1?11.f:15.f,0xb7bcae,tile);
        }
        for(int j=0;j<tier;++j){
            float x=7.f*(j-(tier-1)*.5f);
            b.rect(x-3.5f,17,7,4,ink);
            b.rect(x-2.5f,18,5,2,j<wallLayers(t)?0x70f4d0:0xe56546);
        }
        b.rect(-4,10,8,7,ink);
        if(zoom>1.3f){
            for(int j=-2;j<=2;++j)b.line(1.35f*j,11,1.35f*j,17,0x97866b,.58f);
            b.line(-3,13,3,13,0xebc98e,.56f);
            for(int dir:{-1,1})for(int j=0;j<5;++j){
                float x=dir*(9.f+3.f*j),y=10.f-j;
                b.rect(x-1,y-1.9f,2,1.9f,0xf1dfb3);
                b.line(x,y+1,x,y+6,ink,.54f,.56f);
            }
        }
    }
}
// Show the cut faces below the selected hex. Keeping the upper surface at
// its original coordinates preserves the same picking and movement rules.
void section(Brush& b,Point p,float r,int terrain,int tile){
    constexpr Hue lip[]={0x819a45,0x39694c,0xa49770,0xe0b16c,0xe0c07c,0xc8dbce,0x4598a1};
    float depth=std::min(r*.108f,(r-180)*.45f);
    float run=r*wide*.5f;
    b.origin=p;
    for(int dir:{-1,1}){
        Dice d{hash32(uint32_t(tile+dir+1))};
        auto point=[&](float k,float t){
            return Point{dir*run*k,r*(1-.5f*k)+depth*t};
        };
        auto band=[&](float t,float end,Hue h,float alpha=1.f){
            b.poly(h,{point(0,t),point(1,t),point(1,end),point(0,end)},alpha);
        };
        Hue rock=terrain==6?0x176680:terrain==2||terrain==5?0x65645e:0x8f6242;
        rock=dir>0?mix(rock,ink,.52f):rock;
        band(.9f,1.32f,ink,.32f);
        band(.9f,1.16f,ink,.52f);
        band(-.02f,1.02f,ink);
        band(0,.94f,rock);
        band(.54f,.84f,mix(rock,ink,.33f));
        band(.85f,.94f,mix(rock,ink,.6f));
        for(int i=0;i<15;++i){
            float a=i/15.f,bend=(i+.36f+d.unit()*.42f)/15.f,end=(i+1)/15.f;
            float cut=.3f+d.unit()*.44f;
            b.poly(mix(rock,ink,.44f),{point(a,.16f),point(bend,cut),point(end,.16f)},.74f);
            b.poly(mix(rock,0xffddb0,.44f),{point(a,.16f),point(bend,cut),point(a,.3f+cut*.65f)},.48f);
            if(d.roll(3)==0)
                b.poly(ink,{point(a,.48f),point(bend,.91f),point(bend-.01f,.91f)},.74f);
        }
        band(0,.2f,dir>0?mix(lip[terrain],ink,.42f):lip[terrain]);
        band(.2f,.24f,ink,.38f);
        band(.02f,.05f,0xfff2bf,.7f);
    }
    b.origin={};
}
// Roads are live infrastructure, independent of the baked landscape. Draw
// each link once and layer the entire network so forks have continuous edges.
void roads(Brush& b,const World& w,const Point* pos,const bool* current,const bool* onScreen,float r){
    struct Span {Point a,z;};
    std::vector<Span> links;
    std::vector<Point> junctions;
    auto gate=[&](int i){return pos[i]+Point{0,-.18f*r};};
    for(int i=0;i<N;++i){
        if(!current[i]||(!w.tiles[i].road()&&!w.tiles[i].pop))continue;
        if(onScreen[i]&&w.tiles[i].road())junctions.push_back(gate(i));
        for(int e=0;e<3;++e){
            int j=neighbor(w,i,e);
            if(j<0||!current[j]||(!onScreen[i]&&!onScreen[j])||!roadLink(w,i,j))continue;
            Point a=gate(i),z=gate(j);
            float next=adjacentX(w,r,a.x,z.x);
            links.push_back({a,{next,z.y}});
            if(next!=z.x)links.push_back({{a.x+z.x-next,a.y},z});
        }
    }
    if(links.empty()&&junctions.empty())return;
    const float width=std::max(2.5f,.135f*r);
    auto course=[&](float weight,Hue c){
        auto paint=b.pen(c);
        for(auto route:links)b.rt->DrawLine(route.a,route.z,paint,width*weight);
        float hub=width*(.42f+.38f*weight);
        for(auto p:junctions)b.rt->FillEllipse({p,hub,hub},paint);
    };
    course(1,0x583e2d);
    course(.76f,0xffdb91);
    if(r<46)return;
    course(.55f,0xcd9355);
    // Cut stones sit between two continuous light shoulders. Stop the
    // joints short of the junction surface where adjoining courses meet.
    for(auto route:links){
        Point d=route.z+route.a*(-1);
        Point side={-.023f*d.y,.023f*d.x};
        for(int k=2;k<=16;++k){
            Point p=route.a+d*(k/18.f);
            b.rt->DrawLine(p+side,p+side*(-1),b.pen(0x764226,.65f),width*.076f);
        }
    }
    for(auto p:junctions){
        float size=width*.44f;
        b.rt->DrawEllipse({p,size,size},b.pen(0x8c5931),width*.08f);
        b.rt->FillEllipse({p,size*.68f,size*.68f},b.pen(0xffda8e));
    }
}
void tradeLine(Brush& b,const World& w,const Camera& cam,int s,int a,int z,float time){
    int f=capital(w,a),t=capital(w,z);
    if(f<0||t<0)return;
    bool partner=s>=0&&(w.ally(s,a)||w.ally(s,z));
    if(!partner&&(!visible(w,s,f)||!visible(w,s,t)))return;
    if(partner&&(!(w.tiles[f].seen&(1<<s))||!(w.tiles[t].seen&(1<<s))))return;
    Point p=center(cam,f),q=center(cam,t);
    float dx=adjacentX(w,cam.r,p.x,q.x)-p.x,dy=q.y-p.y;
    int n=std::max(1,int(std::hypot(dx,dy)/10));
    for(int i=0;i<n;++i){
        float k=(i+std::fmod(time*1.4f,1.f))/n;
        Point at={p.x+dx*k-dy*k*(1-k)*.34f,p.y+dy*k+dx*k*(1-k)*.34f};
        at.x=adjacentX(w,cam.r,cam.period?cam.pivot:cam.x+cam.r*wide*(w.cols*.5f-.25f),at.x);
        int tile=pick(cam,at.x,at.y);
        if(!w.inside(tile)||(!partner&&!visible(w,s,tile)))continue;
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
    bool stale=cache.key.Get()!=rt||cache.seed!=w.seed||cache.cols!=w.cols||cache.rows!=w.rows;
    for(int i=0;!stale&&i<N;++i)stale=cache.biomes[i]!=w.tiles[i].terrain;
    if(stale)bake(cache,b,fonts,w);
    if(!cache.hex)return;
    const float r=cam.r,scale=r/radius;
    b.rect(0,0,1440,900,water);
    if(cache.plate){
        float ratio=r/cache.paper.r,left=cam.x-cache.paper.x*ratio,top=cam.y-cache.paper.y*ratio;
        auto extent=cache.plate->GetSize();
        if(cam.period){
            // Use exactly one longitude cycle per strip, with filtering inside
            // the baked collar. The same projection is used by pick and center.
            float span=r*wide*cam.period;
            float src=cache.paper.x-.25f*wide*cache.paper.r;
            D2D1_RECT_F clip{src,0,src+span/ratio,extent.height};
            float start=cam.x-.25f*wide*r;
            start-=std::ceil(start/span)*span;
            for(float x=start;x<1440;x+=span)
                rt->DrawBitmap(cache.plate.Get(),{x,top,x+span,top+ratio*extent.height},1,D2D1_BITMAP_INTERPOLATION_MODE_LINEAR,clip);
        }else if(w.wraps()){
            float src=cache.paper.x-.8660254f*cache.paper.r;
            float width=(w.cols+.5f)*wide*cache.paper.r;
            left+=src*ratio;
            rt->DrawBitmap(cache.plate.Get(),{left,top,left+width*ratio,top+ratio*extent.height},1,D2D1_BITMAP_INTERPOLATION_MODE_LINEAR,{src,0,src+width,extent.height});
        }else rt->DrawBitmap(cache.plate.Get(),{left,top,left+ratio*extent.width,top+ratio*extent.height});
    }
    D2D1_MATRIX_3X2_F transform{};
    rt->GetTransform(&transform);
    auto symbol=[&](ID2D1Geometry* path,Point at,float size,Hue color,float alpha,float stroke){
        D2D1_MATRIX_3X2_F m{transform._11*size,transform._12*size,transform._21*size,transform._22*size,
            at.x*transform._11+at.y*transform._21+transform._31,at.x*transform._12+at.y*transform._22+transform._32};
        rt->SetTransform(m);
        if(stroke>0)rt->DrawGeometry(path,b.pen(color,alpha),stroke/size);
        else rt->FillGeometry(path,b.pen(color,alpha));
        rt->SetTransform(transform);
    };
    auto hex=[&](Point at,float size,Hue color,float alpha,float stroke=0){
        symbol(cache.hex.Get(),at,size,color,alpha,stroke);
    };
    Point pos[N];bool current[N]{},known[N]{},onScreen[N]{};
    for(int i=0;i<N;++i)if(w.inside(i)){
        const auto& t=w.tiles[i];
        current[i]=visible(w,viewer,i);
        known[i]=current[i]||(viewer>=0&&(t.seen&(1<<viewer)));
        Point p=pos[i]=center(cam,i);
        onScreen[i]=p.x>-r&&p.y>-r&&p.x<1440+r&&p.y<900+r;
        if(onScreen[i]&&known[i])surface(b,cache,p,t,i,r);
    }
    for(int i=0;i<N;++i)if(onScreen[i]){
        const auto& t=w.tiles[i];
        Point p=pos[i];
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
            if(t.owner>=0)hex(p,r,colors[t.owner],t.terrain==6?.22f:.125f);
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
        else if(current[i]&&t.owner>=0)hex(p,r,colors[t.owner],.34f,1);
        if(!current[i]||t.owner<0)continue;
        for(int e=0;e<6;++e){
            int n=neighbor(w,i,e);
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
    if(w.inside(hover)&&hover!=selection){
        hex(pos[hover],r-2,0xfff5cc,.16f);
        hex(pos[hover],r-2,0xfff9da,.97f,2);
    }
    if(w.inside(selection)){
        Point p=pos[selection];
        if(r>180&&onScreen[selection]&&known[selection])
            section(b,p,r,w.tiles[selection].terrain,selection);
        hex(p,r-4,0xffd678,.17f+.06f*std::sin(time*4));
        hex(p,r-4,ink,.85f,6);
        hex(p,r-4,0xffdb75,1,3);
        for(int i=0;i<6;++i){
            Point z=p+corner[i]*(r-4);
            rt->FillEllipse({z,3.2f,3.2f},b.pen(0xfff5c0));
        }
    }
    roads(b,w,pos,current,onScreen,r);
    float unit=std::min({r*.018f,std::max(scale,.85f),2.25f});
    for(int i=0;i<N;++i)if(known[i]&&onScreen[i]){
        const auto& t=w.tiles[i];
        Point p=pos[i];
        if(current[i]&&t.pop>0){
            town(b,p+Point{0,-.18f*r},t,t.owner<0?0:w.civ[t.owner].era,scale*.86f,time);
        }
        if((current[i]||!w.uncharted)&&t.resource>0&&t.resource<=DuneOasis){
            Point at=p+Point{-.48f,-.39f}*r;
            if(r>=29)deposit(b,at,t.resource,unit);
            else{
                constexpr Hue material[]={0,0xffcf63,0xf49669,0xffecbd,0xc8a3ff,0xffef12,0x45e2df};
                rt->FillEllipse({at,unit*12,unit*12},b.pen(ink));
                // Even at map fit, a gold bar differs from a round grain dot.
                if(t.resource==DuneGold)
                    rt->FillRectangle({at.x-9*unit,at.y-5*unit,at.x+9*unit,at.y+5*unit},b.pen(material[t.resource]));
                else rt->FillEllipse({at,unit*8,unit*8},b.pen(material[t.resource]));
            }
            if(!current[i])rt->FillEllipse({at,unit*11,unit*11},b.pen(ink,.39f));
        }
        if(!current[i])continue;
        if(t.pop>0&&r>=65){
            std::string name=cityName(t)+"  "+std::to_string(t.pop);
            if(name.size()*6.5f+12>wide*r+10)name=std::to_string(t.pop);
            Point l=p+Point{0,.695f*r};
            float half=6+3.25f*name.size();
            rt->FillRoundedRectangle({{l.x-half,l.y-9,l.x+half,l.y+9},3,3},b.pen(ink,.94f));
            b.label(cache,l,name,banner(t));
        }
        bool alarm=t.damage||(t.disaster&&t.pop);
        if(cache.shield&&r>=36&&t.owner>=0&&t.terrain!=6&&!t.army){
            Point at=p+Point{.56f,alarm?.20f:-.395f}*r;
            float size=std::clamp(.105f*r,5.4f,17.f);
            symbol(cache.shield.Get(),at,size,ink,.8f,0);
            symbol(cache.shield.Get(),at,size,ink,.94f,size*.25f+2.4f);
            symbol(cache.shield.Get(),at,size,0xffbc52,1,size*.25f);
        }
        if(alarm){
            Point a=p+Point{.48f*r,-.39f*r};
            float size=std::min(10.f,.17f*r);
            rt->FillEllipse({a,size,size},b.pen(0xc04422));
            rt->DrawEllipse({a,size,size},b.pen(0xffd393,.68f+.31f*std::sin(time*4)),2);
            if(r>=44)b.label(cache,a,"!",0xffffff);
        }
    }
}
#endif
}
