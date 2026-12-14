#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <deque>
#include <string>
#include <vector>
#include <random>
#include <cstdint>
#include <utility>
#include <cassert>

namespace riven {
using std::min;
using std::max;
using std::clamp;
using std::string;
using std::vector;
constexpr float pi=3.14159265f;
struct V {
    float x=0,z=0;
    V operator+(V p) const {return {x+p.x,z+p.z};}
    V operator-(V p) const {return {x-p.x,z-p.z};}
    V operator*(float k) const {return {x*k,z*k};}
    V operator/(float k) const {return {x/k,z/k};}
    V& operator+=(V p){return *this=*this+p;}
};
inline float dot(V a,V b){return a.x*b.x+a.z*b.z;}
inline float sq(V d){return dot(d,d);}
inline float len(V d){return sqrtf(sq(d));}
inline float dist(V a,V b){return len(a-b);}
inline V norm(V v){return v/max(0.0001f,len(v));}
inline V perp(V v){return {-v.z,v.x};}
inline V unit(float a){return {cosf(a),sinf(a)};}
inline float bell(float t){return expf(-t*t);}
enum class MapId {Sound, Narrows, Divide, Badlands, Delta};
enum class Surface {Plain, Road, Ridge, Marsh, Shoal, Water, Salt, Reeds};
struct TerrainRule {
    const char* name;
    const char* hint;
    float speed=1,damage=1,vision=1;
};
inline const TerrainRule& rule(Surface terrain){
    static constexpr TerrainRule rules[]={
        {"Open ground","Normal movement and protection"},
        {"Hardpack","Speed +30%   /   Damage taken +10%",1.3f,1.1f},
        {"High ground","Ground vision +25%   /   Speed -15%",.85f,1,1.25f},
        {"Marsh","Damage taken -20%   /   Speed -30%",.70f,.8f},
        {"Shoals","Ship speed -25%   /   Raiders can cross",.75f},
        {"Deep water","Ship speed +10%   /   No raider crossing",1.1f},
        {"Salt flats","Speed +15%   /   Ground vision -20%",1.15f,1,.8f},
        {"Reed beds","Speed, damage taken and vision -15%",.85f,.85f,.85f},
    };
    return rules[int(terrain)];
}
// Dimensions, shoreline and elevations belong to the match, never to the process.
struct Landscape {
    MapId id;
    int W,H,N;
    V middle;
    float scale;
    explicit Landscape(MapId map=MapId::Sound):id(map),W(192+96*int(map)),H(120+60*int(map)),
        N(W*H),middle{W*.5f,H*.5f},scale(W/192.f){}
    bool frontier()const{return id==MapId::Badlands||id==MapId::Delta;}
    const char* name()const{
        static constexpr const char* names[]={"Riven Sound","Twin Narrows","Frost Divide","Rust Badlands","Verdant Delta"};
        return names[int(id)];
    }
    V mirror(V p,int side)const{
        if(side==2)return {p.x,H-p.z};
        if(side==3)return {W-p.x,p.z};
        return side?middle*2-p:p;
    }
    V home(int s)const{return mirror({30*scale,96*scale},s);}
    V local(V p,int s)const{return mirror(p+home(0)-V{30,96},s);}
    V bounds(V p,float r=1)const{return {clamp(p.x,r,W-r),clamp(p.z,r,H-r)};}
    int cell(V p)const{return clamp((int)p.z,0,H-1)*W+clamp((int)p.x,0,W-1);}
    V pos(int i)const{return {i%W+.5f,i/W+.5f};}
    bool island(V p)const{return sq(p-middle)<145*scale*scale&&coast(p)>0;}
    bool reef(V p)const;
    float coast(V p)const;
    float height(V p)const;
    float relief(V p)const;
    Surface surface(V p,float d)const;
};
enum Domain {Land,Sea,Air,Hover,Shallow,Reef};
enum Kind {Raider,Tank,Truck,Arty,Boat,Cruiser,Sub,Ship,Jet,Ferry,Gunship,Bomber,Engineer,Leviathan,
           HQ,Mine,Power,Factory,Yard,Field,Core,Radar,Jammer,Depot,Turret,Flak,ShieldHub,ShieldPack,
           Pontoon,Relay,Fir,Rock,Ore,Scrub,Anchor,Rig,Sonar,Drydock,Buoy,Barge,MeshCount};
struct Spec {
    const char* name; const char* hint; Domain domain;
    float size,hp,cost,seconds,speed,range,damage,delay;
};
inline constexpr Spec spec[]={
    {"Hover-raider","Fast scout  /  crosses shallow reefs",Reef,1.05f,86,55,4,8.4f,7,10,.6f},
    {"Main battle tank","Armored line unit  /  defeats raiders",Land,1,235,105,7,4.6f,10,27,1.1f},
    {"Flak truck","Mobile air cover  /  aircraft only",Land,1,125,85,6,5.2f,15,22,.59f},
    {"Siege artillery","Long reach  /  strong against buildings",Land,1.78f,106,195,12,3.2f,27,70,3.4f},
    {"Patrol gunboat","Fast patrol  /  hunts submarines",Sea,1.28f,148,80,5,7.2f,10,17,.82f},
    {"AA cruiser","Air cover  /  light surface attack",Sea,1.55f,275,145,9,5,16,23,.85f},
    {"Stealth submarine","Submerged  /  ambushes heavy ships",Sea,1.37f,177,165,10,5.9f,12,45,1.65f},
    {"Dreadnought","Heavy coastal siege  /  slow turning",Sea,2.93f,525,345,19,3.6f,30,95,3.6f},
    {"Interceptor","Fast scout  /  air targets only",Air,.97f,102,85,6,12,12,27,.68f},
    {"Assault dropship","Auto-ferry  /  carries four ground units",Air,1.45f,169,120,8,10,0,0,0},
    {"Strike gunship","Anti-armor  /  hunts submarines",Air,1.16f,143,123,8,9,10.5f,24,.89f},
    {"Heavy bomber","Area strike  /  rearms at airfield",Air,1.49f,197,245,14,8.3f,6,127,2.5f},
    {"Hover engineer","Builds on land and water  /  repairs allies",Hover,1.05f,172,90,6,6.1f,0,0,0},
    {"Leviathan","Amphibious flagship  /  air operations",Hover,7.2f,2700,1450,52,2.5f,33,166,3.4f},
    {"Command mech","Mobile HQ  /  builds and trains engineers",Shallow,2.26f,1960,0,0,3.8f,12,29,1.1f},
    {"Extractor","On ore only  /  +4 land or +6 offshore",Hover,1.83f,320,90,6},
    {"Power reactor","Adds 12 grid power  /  volatile",Land,2,375,140,8},
    {"Land factory","Builds ground forces  /  costs 2 power",Land,2.8f,820,210,11},
    {"Naval yard","Builds ships  /  costs 2 power",Sea,3,790,215,11},
    {"Airfield","Builds and services aircraft  /  3 power",Land,2.95f,710,235,12},
    {"Tech core","Unlocks four heavy classes  /  4 power",Land,2.15f,537,400,22},
    {"Radar & sonar","Reveals distant contacts  /  2 power",Hover,1.8f,310,125,8},
    {"Jammer","Conceals nearby contacts  /  2 power",Hover,1.72f,300,110,7},
    {"Forward depot","Repairs nearby mobile units for 19 HP/s",Hover,2,460,150,9},
    {"Light turret","Local surface defense  /  1 power",Hover,1.3f,267,105,7,0,10,17,.8f},
    {"Flak battery","Local air defense  /  1 power",Hover,1.35f,255,95,6,0,14,23,.71f},
    {"Base shield","600 shield for nearby buildings and units",Hover,2,440,240,14},
    {"Shield carrier","Mobile shield for nearby allies",Hover,1.23f,175,160,10,5.3f}
};
static_assert(sizeof(spec)/sizeof(*spec)==ShieldPack+1);
inline float shieldRadius(Kind k){return k==ShieldHub?14.f:k==ShieldPack?8.f:0.f;}
inline float shieldMax(Kind k){return k==ShieldHub?600.f:k==ShieldPack?240.f:0.f;}
inline float repairRadius(Kind k){return k==Depot||k==Field||k==Leviathan?9.f:0.f;}
inline bool trainedUnit(Kind k){return k<HQ||k==ShieldPack;}
inline int captureWeight(Kind k,bool fixed=false){
    if(k==HQ)return fixed?0:3;
    if(!trainedUnit(k)||spec[k].domain==Air)return 0;
    if(k==Leviathan)return 4;
    if(k==Ship)return 3;
    if(k==Tank||k==Cruiser)return 2;
    return 1;
}
// Target classes are independent of which terrain the unit can move across.
enum TargetClass : unsigned {OnLand=1,OnWater=2,InAir=4,Submerged=8};
inline constexpr unsigned targets(Kind k,bool wet=false){
    switch(k){
    case Tank:case Bomber:return OnLand;
    case Truck:case Jet:case Flak:return InAir;
    case Sub:return OnWater;
    case Boat:return OnWater|Submerged;
    case Raider:case Arty:case Ship:case HQ:return OnLand|OnWater;
    case Cruiser:case Leviathan:return InAir|OnLand|OnWater;
    case Gunship:return OnLand|OnWater|Submerged;
    case Turret:return wet?OnWater:OnLand;
    default:return 0;
    }
}
inline const char* domainLabel(TargetClass t){
    return t==OnLand?"Land":t==OnWater?"Sea":t==InAir?"Air":"Sub";
}
inline string targetLabel(Kind k,bool wet=false){
    string list;
    for(auto t:{OnLand,OnWater,InAir,Submerged})if(targets(k,wet)&t){
        if(!list.empty())list+=" / ";
        list+=domainLabel(t);
    }
    return list.empty()?"Support":list;
}
// Each coarse build cell covers two navigation cells. Width and depth double as half extents.
inline V footprint(Kind k){
    switch(k){
    case HQ:case Factory:return {4,4};
    case Yard:return {4,5};
    case Field:return {4,3};
    case Core:return {3,3};
    case Turret:return {1,1};
    default:return {2,2};
    }
}
inline Kind appearance(Kind k,float shore,bool fixed=false){
    if(k==HQ&&fixed)return Anchor;
    if(k<HQ||k>Flak)return k;
    if(k==Radar&&shore<2)return Sonar;
    if(shore>=0)return k;
    if(k==Mine)return Rig;
    if(k==Depot)return Drydock;
    if(k==Turret)return Buoy;
    if(k==Flak)return Barge;
    return k;
}
inline const char* titleOf(Kind model){
    switch(model){
    case Anchor:return "Command Center";
    case Sonar:return "Sonar array";
    case Rig:return "Offshore rig";
    case Drydock:return "Floating depot";
    case Buoy:return "Torpedo buoy";
    case Barge:return "Flak barge";
    default:return spec[model].name;
    }
}
inline float modelScale(Kind model){return model==Turret||model==Buoy?.71f:1.f;}
inline bool heavy(Kind k){return k==Leviathan||k==Arty||k==Sub||k==Ship||k==Bomber;}
inline bool producer(Kind k){return k==Leviathan||k==Factory||k==Yard||k==Field||k==HQ;}
inline int slotsFor(Kind k){return k==HQ?1:k==Factory||k==Yard?5:4;}
inline Kind product(Kind k,int i){
    if(i==4)return k==Yard?Leviathan:ShieldPack;
    return k==HQ?Engineer:k==Leviathan?Kind(Jet+i):Kind(4*(k-Factory)+i);
}
// Live demand and the cost of the front job use the same balance table.
inline constexpr int drain(Kind k){
    constexpr int power[]={
        1,2,1,3, // raider, tank, truck, artillery
        1,2,2,4, // gunboat, cruiser, submarine, dreadnought
        1,2,2,3, // interceptor, dropship, gunship, bomber
        1,8,     // engineer, flagship
        0,0,0,2,2,3,4,2,2,2,1,1, // HQ through flak battery
        4,3 // Base shield and mobile carrier
    };
    static_assert(sizeof(power)/sizeof(*power)==ShieldPack+1);
    return k>=Raider&&k<=ShieldPack?power[k]:0;
}
inline constexpr int supply(Kind k){return k==HQ?6:k==Power?12:0;}
inline float airY(Kind k){return spec[k].domain==Air?4.6f:0;}

// A cached field per shared destination lets formations round the long peninsulas.
struct Navigation : Landscape {
    struct Flow {int goal;Domain domain; vector<int> next;};
    vector<float> depth;
    vector<Surface> tiles;
    std::deque<Flow> cache;
    Navigation(){load(MapId::Sound);}
    void load(MapId map){
        if(map==id&&!depth.empty())return;
        static_cast<Landscape&>(*this)=Landscape(map);
        cache.clear();depth.resize(N);tiles.resize(N);
        for(int i=0;i<N;++i){
            depth[i]=coast(pos(i));
            tiles[i]=surface(pos(i),depth[i]);
        }
    }
    const TerrainRule& terrain(V p)const{return rule(tiles[cell(p)]);}
    Kind model(Kind k,V p,bool fixed=false)const{return appearance(k,coast(p),fixed);}
    bool ok(int i,Domain d) const {
        if(i<0||i>=N||i%W==0||i%W==W-1||i<W||i>=N-W) return false;
        if(d==Shallow)return depth[i]>-3;
        if(d==Reef)return tiles[i]==Surface::Shoal||depth[i]>0;
        return d==Sea?depth[i]<-.68f:d!=Land||depth[i]>.58f;
    }
    V snap(V p,Domain d,int region=-1) const {
        p=bounds(p,1.5f);
        if(d==Hover||d==Air)return p;
        if(d==Shallow&&dist(p,middle)<13*scale)p.z=middle.z+(p.z<middle.z?-19.f:19.f)*scale;
        int i=cell(p);
        auto valid=[&](int j){
            // The walking HQ cannot cross the deep ring or request a ferry.
            if(d==Shallow&&frontier()&&sq(pos(j)-middle)<144*scale*scale)return false;
            return ok(j,d)&&(region<0||int(island(pos(j)))==region);
        };
        if(valid(i))return p;
        int best=-1;float score=1e9f;
        for(int r=1;r<W;++r){
            auto check=[&](int x,int z){
                if(x<0||z<0||x>=W||z>=H)return;
                int j=z*W+x;
                float q=sq(p-pos(j));
                if(q<score&&valid(j)){score=q;best=j;}
            };
            for(int a=-r;a<=r;++a){
                check(i%W+a,i/W-r);check(i%W+a,i/W+r);
                check(i%W-r,i/W+a);check(i%W+r,i/W+a);
            }
            if(best>=0&&score<(r+.25f)*(r+.25f))return pos(best);
        }
        return best>=0?pos(best):p;
    }
    V next(V p,V target,Domain d){
        if(d==Hover||d==Air)return target;
        int src=cell(p),g=cell(target);
        if(src==g)return target;
        if(!ok(src,d))return snap(p,d);
        // Walk the grid boundaries crossed by the segment. Fixed samples can
        // miss a sliver of deep water and strand a group at a bend in a bank.
        auto clear=[&](V a,V b){
            int at=cell(a),end=cell(b);
            int dx=b.x>a.x?1:-1,dz=b.z>a.z?W:-W;
            float ax=fabsf(b.x-a.x),az=fabsf(b.z-a.z);
            float x=dx>0?floorf(a.x)+1-a.x:a.x-floorf(a.x);
            float z=dz>0?floorf(a.z)+1-a.z:a.z-floorf(a.z);
            while(at!=end){
                if(at/W==end/W||(at%W!=end%W&&x*az<z*ax)){at+=dx;++x;}
                else{at+=dz;++z;}
                if(!ok(at,d))return false;
            }
            return true;
        };
        float remaining=sq(p-target);
        if(remaining<24*24&&clear(p,target))return target;
        auto f=std::find_if(cache.begin(),cache.end(),[&](auto& a){return a.goal==g&&a.domain==d;});
        // Share a long route only if the two destinations have an unobstructed
        // connection. On approach, peel off toward the precise formation slot.
        if(f==cache.end()&&remaining>18*18){
            f=std::find_if(cache.begin(),cache.end(),[&](auto& a){
                return a.domain==d&&a.next[src]>=0&&sq(pos(a.goal)-target)<12*12&&clear(pos(a.goal),target);
            });
        }
        if(f==cache.end()){
            if(cache.size()>=72)cache.pop_front();
            cache.push_back({g,d,vector<int>(N,-1)});
            f=cache.end()-1;
            vector<int> q={g};q.reserve(N);f->next[g]=g;
            for(size_t at=0;at<q.size();++at){
                int j=q[at];
                for(int step:{1,-1,W,-W,W+1,W-1,-W+1,-W-1}){
                    int k=j+step;
                    if(!ok(k,d)||f->next[k]>=0)continue;
                    if(abs(step)!=1&&abs(step)!=W&&
                       (!ok(j+(step>0?W:-W),d)||!ok(j+(k%W-j%W),d)))continue;
                    f->next[k]=j;q.push_back(k);
                }
            }
        }
        int h=f->next[src];
        if(h<0)return p;
        for(int i=0;i<4&&h!=f->goal;++i){
            int k=f->next[h];V b=pos(k);
            if(!clear(p,b))break;
            h=k;
        }
        return h==g?target:pos(h);
    }
};
}
