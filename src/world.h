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
inline constexpr int maxSides=8;
constexpr int ticksPerSecond=20;
inline constexpr const char* weatherName[]={"Clear","Fog","Rain","Snow"};
inline constexpr const char* paintName[]={"Cyan","Amber","Mint","Sapphire","Pearl","Orchid","Lagoon","Copper","Ion","Aurora"};
inline constexpr unsigned paintColor[]={0x55deff,0xffc34e,0x51ff9f,0x78aaff,0xe7f7ff,0xff87db,0x22ebcb,0xff9756,0xb5f865,0xb19bff};
inline constexpr int paintUnlock[]={1,1,5,5,10,50,55,60,75,100};
inline constexpr int paintCount=sizeof(paintName)/sizeof(*paintName);
static_assert(paintCount==sizeof(paintColor)/sizeof(*paintColor)&&paintCount==sizeof(paintUnlock)/sizeof(*paintUnlock));
inline constexpr const char* skinName[]={"Standard","Brass","Glacier","Obsidian"};
constexpr int weatherCycle=120,clearSeconds=75;
// Simulation time, including after a restore or a speed change.
inline int weatherAt(int ticks,int seed){
    int seconds=ticks/ticksPerSecond;
    return seconds%weatherCycle<clearSeconds?0:1+(seed+seconds/weatherCycle)%3;
}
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
enum class MapId {
    Sound, Narrows, Divide, Badlands, Delta,
    Serpent, Icebreaker, Copper, Heron, Quarry, Luna, Switchback, Glass, Malachite, Thorn,
    Compass, Ember, Orchid, White, Mirror, Crown, Whale, Crescent, Foundry, Starfall, Count
};
inline constexpr int mapCount=int(MapId::Count);
enum class Surface {Plain, Road, Ridge, Marsh, Shoal, Water, Salt, Reeds};
struct Battlefield {
    const char* name;
    const char* route;
    int width;
    int biome;
    bool frontier;
};
// Preserve the first five IDs. Palette and dimensions are independent of
// match type, so a duel can have the same salt flats as a large frontier.
inline constexpr Battlefield battlefields[]={
    {"Riven Sound",   "An island, a shallow crossing and two coastal paths.",192,0,false},
    {"Twin Narrows",  "Narrow sea lanes, high ridges and three reef crossings.",288,1,false},
    {"Frost Divide",  "Long supply routes, fjords and snowy ridges.",384,2,false},
    {"Rust Badlands", "Dry canyons and raised roads around a salt lake.",480,3,true},
    {"Verdant Delta", "Branching waterways cut through wooded reed beds.",576,4,true},
    {"Serpent Reach", "A winding river doubles back through the lowlands.",336,4,false},
    {"Icebreaker",    "Slanted fjords cut across a long glacial valley.",384,2,false},
    {"Copper Wells",  "Three deep pools linked by narrow salt channels.",288,3,false},
    {"Heron Keys",    "Long wetland spurs shelter the inner lagoon.",384,4,false},
    {"Split Quarry",  "Stepped stone banks enclose a flooded quarry.",336,3,false},
    {"Luna Crater",   "Two diagonal inlets open onto a vast crater lake.",432,2,false},
    {"Switchback",    "A zigzag canal with sharp turns and short crossings.",288,1,false},
    {"Glass Harbors", "Forked ice channels lead into two secluded harbors.",432,2,false},
    {"Malachite Bay", "Curving headlands wrap around two sheltered bays.",384,0,false},
    {"Thorn Strait",  "Jagged ridges alternate along a deep sea lane.",336,1,false},
    {"Compass Lake",  "Four long arms divide the coast into quadrants.",528,0,true},
    {"Ember Rifts",   "Diagonal rifts cut the salt plateau into wedges.",576,3,true},
    {"Orchid Basin",  "Lobed coves fan out around an island of reeds.",480,4,true},
    {"White Narrows", "Ice shelves pinch the mouths of a broad inner lake.",576,2,true},
    {"Mirror Salt",   "Twin salt lakes face a deep central basin.",528,3,true},
    {"Crown Marsh",   "Tidal creeks split the lowland roads into fingers.",576,4,true},
    {"Whale Sound",   "A narrow waist opens into broad coastal waters.",480,1,true},
    {"Crescent Shelf","Curved channels skirt the twin mountain shelves.",528,0,true},
    {"Foundry Locks", "Rectangular docks flank the central shipping canal.",576,3,true},
    {"Starfall",      "Eight glacial arms radiate from the island.",576,2,true}
};
static_assert(sizeof(battlefields)/sizeof(*battlefields)==mapCount);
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
    static constexpr int colossalSize=1152;
    bool colossal;
    int W,H,N,seed;
    V middle;
    float scale;
    explicit Landscape(MapId map=MapId::Sound,int variant=0,bool giant=false):id(map),colossal(giant&&battlefields[int(map)].frontier),
        W(colossal?colossalSize:battlefields[int(map)].width),H(colossal?W:W*5/8),
        N(W*H),seed(clamp(variant,0,999999)),middle{W*.5f,H*.5f},scale(W/192.f){}
    bool frontier()const{return battlefields[int(id)].frontier;}
    const char* name()const{return battlefields[int(id)].name;}
    const char* route()const{return battlefields[int(id)].route;}
    int biome()const{return battlefields[int(id)].biome;}
    Surface bank()const{return biome()==3?Surface::Salt:biome()==4?Surface::Reeds:Surface::Marsh;}
    V mirror(V p,int side)const{
        // Inner starts share the outer starts' orientation, one bay over.
        if(colossal&&side>=4){
            p.x+=44*scale;
            if(side&1)p.x=W-p.x;
            if(side>=6)p.z=H-p.z;
            return p;
        }
        if(side==2)return {p.x,H-p.z};
        if(side==3)return {W-p.x,p.z};
        return side?middle*2-p:p;
    }
    V home(int s)const{return mirror({30*scale,(colossal?162.f:96.f)*scale},s);}
    V site(V p)const;
    V local(V p,int s)const{return mirror(p+home(0)-V{30,96},s);}
    V bounds(V p,float r=1)const{return {clamp(p.x,r,W-r),clamp(p.z,r,H-r)};}
    int cell(V p)const{return clamp((int)p.z,0,H-1)*W+clamp((int)p.x,0,W-1);}
    V pos(int i)const{return {i%W+.5f,i/W+.5f};}
    bool island(V p)const;
    bool reef(V p)const;
    float coast(V p)const;
    float height(V p)const;
    float relief(V p)const;
    Surface surface(V p,float d)const;
};
enum Domain {Land,Sea,Air,Hover,Shallow,Reef};
enum Kind {Raider,Tank,Truck,Arty,Boat,Cruiser,Sub,Ship,Jet,Ferry,Gunship,Bomber,Engineer,Leviathan,
           HQ,Mine,Power,Factory,Yard,Field,Core,Radar,Jammer,Depot,Turret,Flak,ShieldHub,ShieldPack,
           Pontoon,Relay,Fir,Rock,Ore,Scrub,Anchor,Rig,Sonar,Drydock,Buoy,Barge,
           Behemoth,Tempest,Vanguard,Mole,Salvager,Fortress,Kraken,GhostSub,LandingShip,Sweeper,
           Phantom,Valkyrie,Swarm,Eclipse,MeshCount};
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
    {"Stealth submarine","Tidal surge  /  speeds and repairs ships",Sea,1.37f,177,165,10,5.9f,12,45,1.65f},
    {"Dreadnought","Heavy coastal siege  /  slow turning",Sea,2.93f,525,345,19,3.6f,30,95,3.6f},
    {"Interceptor","Fast scout  /  air targets only",Air,.97f,102,85,6,12,12,27,.68f},
    {"Assault dropship","Auto-ferry  /  carries four ground units",Air,1.45f,169,120,8,10,0,0,0},
    {"Strike gunship","Anti-armor  /  hunts submarines",Air,1.16f,143,123,8,9,10.5f,24,.89f},
    {"Heavy bomber","Area strike  /  rearms at airfield",Air,1.49f,197,245,14,8.3f,6,127,2.5f},
    {"Hover engineer","Builds on land and water  /  repairs allies",Hover,1.05f,172,90,6,6.1f,0,0,0},
    {"Leviathan","Amphibious carrier  /  three simultaneous targets",Hover,7.2f,2700,1450,52,2.5f,33,166,3.4f},
    {"Command mech","Mobile HQ  /  builds and trains engineers",Shallow,2.26f,1960,0,0,3.8f,12,29,1.1f},
    {"Extractor","On ore only  /  +4 land or +6 offshore",Hover,1.83f,320,90,6},
    {"Power reactor","Adds 12 grid power  /  volatile",Land,2,375,140,8},
    {"Land factory","Builds ground forces  /  costs 2 power",Land,2.8f,820,210,11},
    {"Naval yard","Builds ships  /  costs 2 power",Sea,3,790,215,11},
    {"Airfield","Builds and services aircraft  /  3 power",Land,2.95f,710,235,12},
    {"Tech core","Unlocks heavy units and all three flagships",Land,2.15f,537,400,22},
    {"Radar & sonar","Reveals distant contacts  /  2 power",Hover,1.8f,310,125,8},
    {"Jammer","Conceals nearby contacts  /  2 power",Hover,1.72f,300,110,7},
    {"Forward depot","Repairs nearby mobile units for 19 HP/s",Hover,2,460,150,9},
    {"Turret","Local surface defense  /  1 power",Hover,1.3f,267,105,7,0,10,17,.8f},
    {"Flak battery","Local air defense  /  1 power",Hover,1.35f,255,95,6,0,14,23,.71f},
    {"Base shield","600 shield for nearby buildings and units",Hover,2,440,240,14},
    {"Shield carrier","Mobile shield for nearby allies",Hover,1.23f,175,160,10,5.3f},
    // Keep the original ABN1 scenery and building variants in their asset slots.
    {},{},{},{},{},{},{},{},{},{},{},{},
    {"Behemoth","Land fortress  /  three simultaneous targets",Land,3.9f,2950,1350,50,2.8f,26,119,2.35f},
    {"Tempest","Air fortress  /  three simultaneous targets",Air,4.3f,1560,1500,54,5.3f,21,70,1.25f},
    {"Vanguard mech","Jumps into groups  /  slam and armor",Land,1.45f,330,225,13,5.1f,6,36,1.3f},
    {"Mole","Burrows on approach  /  disables structures",Land,1.2f,152,185,12,5.3f,5,21,1.2f},
    {"Salvage crawler","Recovers wrecks  /  rebuilds at tier 3",Land,1.32f,170,130,8,5.4f},
    {"Mobile fortress","Stop for 2s  /  shield, siege and flak",Land,2.36f,650,495,28,2.8f,23,65,2.8f},
    {"Kraken","Four autonomous attack subs  /  regrows losses",Sea,2,320,355,21,4.5f,16,14,1.4f},
    {"Ghost sub","False contacts  /  jams coastal defenses",Sea,1.45f,143,205,13,6.4f,9,12,1.5f},
    {"Landing carrier","Amphibious ramp  /  carries eight land units",Hover,2.65f,480,280,17,4.2f,13,19,1.1f},
    {"Minesweeper","Clears mines  /  recon drone spots ambushes",Hover,1.2f,136,115,8,6.7f},
    {"Phantom","Cloaked strike  /  evades return fire",Air,1.12f,120,210,12,11,9,54,2.1f},
    {"Valkyrie","Repairs units  /  evacuates critical armor",Air,1.5f,162,195,11,9.2f},
    {"Swarm carrier","Twelve combat drones  /  regenerates losses",Air,2.2f,355,430,26,5.8f,15,8,1.55f},
    {"Eclipse","Orbital beam  /  intercepts satellite passes",Air,2.35f,375,640,35,4.8f,24,96,4.3f}
};
static_assert(sizeof(spec)/sizeof(*spec)==MeshCount);
inline constexpr bool flagship(Kind k){return k==Leviathan||k==Behemoth||k==Tempest;}
inline bool submarine(Kind k){return k==Sub||k==GhostSub||k==Kraken;}
inline bool deckPlane(Kind k){return (k>=Jet&&k<=Bomber)||k==Phantom||k==Valkyrie;}
inline bool transport(Kind k){return k==Ferry||k==LandingShip;}
inline float shieldRadius(Kind k){return k==ShieldHub?14.f:k==ShieldPack||k==Fortress?8.f:0.f;}
inline float shieldMax(Kind k){return k==ShieldHub?600.f:k==Fortress?335.f:k==ShieldPack?240.f:0.f;}
inline float repairRadius(Kind k){return k==Depot||k==Field||k==Leviathan?9.f:0.f;}
inline constexpr float radarRadius(int tier){return 48.f+12.f*(tier-1);}
inline constexpr float sonarRadius(int tier){return 33.f+8.25f*(tier-1);}
inline constexpr float jammerRadius(int tier){return 20.f+5.f*(tier-1);}
inline bool trainedUnit(Kind k){return (k>=Raider&&k<HQ)||k==ShieldPack||flagship(k)||(k>=Vanguard&&k<MeshCount);}
inline int captureWeight(Kind k,bool fixed=false){
    if(k==HQ)return fixed?0:3;
    if(!trainedUnit(k)||spec[k].domain==Air)return 0;
    if(flagship(k))return 4;
    if(k==Ship||k==Fortress)return 3;
    if(k==Tank||k==Cruiser||k==Vanguard||k==LandingShip||k==Kraken)return 2;
    return 1;
}
// Target classes are independent of which terrain the unit can move across.
enum TargetClass : unsigned {OnLand=1,OnWater=2,InAir=4,Submerged=8};
inline constexpr unsigned targets(Kind k,bool wet=false){
    switch(k){
    case Vanguard:case Mole:case Tank:case Bomber:return OnLand;
    case Truck:case Jet:case Flak:return InAir;
    case GhostSub:case Sub:return OnWater;
    case Kraken:case Boat:return OnWater|Submerged;
    case Eclipse:case LandingShip:case Raider:case Arty:case Ship:case HQ:return OnLand|OnWater;
    case Swarm:case Fortress:case Phantom:case Cruiser:case Leviathan:case Behemoth:case Tempest:return InAir|OnLand|OnWater;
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
inline bool heavy(Kind k){return flagship(k)||k==Arty||k==Sub||k==Ship||k==Bomber||k==Kraken||k==Fortress||k==Swarm||k==Eclipse;}
inline bool producer(Kind k){return k==Leviathan||k==Factory||k==Yard||k==Field||k==HQ;}
inline int slotsFor(Kind k){return k==HQ?1:k==Factory?10:k==Yard||k==Field?9:4;}
inline Kind product(Kind k,int i){
    if(k==Factory&&i>=6)return Kind(Vanguard+i-6);
    if(k==Yard&&i>=5)return Kind(Kraken+i-5);
    if(k==Field&&i>=5)return Kind(Phantom+i-5);
    if(i==5)return Behemoth;
    if(i==4)return k==Yard?Leviathan:k==Field?Tempest:ShieldPack;
    return k==HQ?Engineer:k==Leviathan?Kind(Jet+i):Kind(4*(k-Factory)+i);
}
// Live demand and the cost of the front job use the same balance table.
inline constexpr int drain(Kind k){
    constexpr int power[]={
        1,2,1,3, // raider, tank, truck, artillery
        1,2,2,4, // gunboat, cruiser, submarine, dreadnought
        1,2,2,3, // interceptor, dropship, gunship, bomber
        1,8,     // engineer, Leviathan
        0,0,0,2,2,3,4,2,2,2,1,1, // HQ through flak battery
        4,3 // Base shield and mobile carrier
    };
    static_assert(sizeof(power)/sizeof(*power)==ShieldPack+1);
    constexpr int specialistPower[]={3,2,2,5,4,2,3,1,3,2,5,6};
    static_assert(std::size(specialistPower)==MeshCount-Vanguard);
    if(k>=Vanguard&&k<MeshCount)return specialistPower[k-Vanguard];
    return flagship(k)?8:k>=Raider&&k<=ShieldPack?power[k]:0;
}
inline constexpr int supply(Kind k){return k==HQ?6:k==Power?12:0;}
inline float airY(Kind k){return k==Eclipse?8.f:spec[k].domain==Air?4.6f:0;}

// A cached field per shared destination lets formations round the long peninsulas.
struct Navigation : Landscape {
#ifdef __wasi__
    // Full grid indices consume 57 MiB for 72 large-map flows. A route
    // always moves to a neighbouring cell, so store its direction instead.
    struct Flow {int goal;Domain domain; vector<int8_t> next;};
    int nextCell(const Flow& flow,int i)const{
        const int offset[]={0,1,-1,W,-W,W+1,W-1,-W+1,-W-1};
        const int code=flow.next[i];
        return code<0?-1:i-offset[code];
    }
#else
    struct Flow {int goal;Domain domain; vector<int> next;};
    int nextCell(const Flow& flow,int i)const{return flow.next[i];}
#endif
    vector<float> depth;
    vector<Surface> tiles;
    vector<uint8_t> deck;
    uint64_t crossings=0;
    std::array<vector<int>,Reef+1> regions;
    std::deque<Flow> cache;
    // Colossal maps use exact passable rectangles. Shared routes point to
    // a crossing on each rectangle's edge, not a step in every map cell.
    struct RouteGraph {
        struct Box {int left,top,right,bottom,begin=0,end=0;};
        struct Gate {int neighbor,first,last,offset,cost;uint8_t reverse=0;};
        vector<int> owner;
        vector<Box> boxes;
        vector<Gate> gates;
        vector<vector<uint8_t>> paths;
        std::deque<int> saved;
        void build(const Navigation& map,Domain d);
        const vector<uint8_t>& route(int goal);
        V advance(const Navigation& map,V p,V target);
    };
    std::array<RouteGraph,Reef+1> routes;
    Navigation(){load(MapId::Sound);}
    void buildRegions(bool landOnly=false);
    void load(MapId map,int variant=0,bool giant=false){
        if(map==id&&seed==variant&&colossal==giant&&!depth.empty())return;
        static_cast<Landscape&>(*this)=Landscape(map,variant,giant);
        cache.clear();depth.resize(N);tiles.resize(N);deck.clear();crossings=0;
        for(int i=0;i<N;++i){
            depth[i]=coast(pos(i));
            tiles[i]=surface(pos(i),depth[i]);
        }
        buildRegions();
    }
    const TerrainRule& terrain(V p)const{return rule(tiles[cell(p)]);}
    Kind model(Kind k,V p,bool fixed=false)const{return appearance(k,coast(p),fixed);}
    bool ok(int i,Domain d) const {
        if(i<0||i>=N||i%W==0||i%W==W-1||i<W||i>=N-W) return false;
        if(d==Shallow)return depth[i]>-3;
        if(d==Reef)return tiles[i]==Surface::Shoal||depth[i]>0;
        return d==Sea?depth[i]<-.68f:d!=Land||depth[i]>.58f||(!deck.empty()&&deck[i]);
    }
    bool sameLand(V from,V to)const{
        if(!colossal&&deck.empty())return island(from)==island(to);
        int start=regions[Land][cell(from)];
        return start&&start==regions[Land][cell(to)];
    }
    V snapLarge(V p,Domain d,int region,int required=0)const;
    V snapLand(V p,V from)const{
        if(!colossal){
            if(!deck.empty()&&sameLand(from,p))return bounds(p,1.5f);
            return snap(p,Land,island(from));
        }
        return snapLarge(bounds(p,1.5f),Land,-1,regions[Land][cell(from)]);
    }
    V snap(V p,Domain d,int region=-1) const {
        p=bounds(p,1.5f);
        if(d==Hover||d==Air)return p;
        if(colossal)return snapLarge(p,d,region);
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
    // Restore shared routes from the compact (goal,domain) keys in a save.
    void cacheFlow(int g,Domain d){
        if(colossal)return; // Rectangle routes are independent of cache order.
        if(cache.size()>=72)cache.pop_front();
        cache.push_back({g,d,{}});
        auto& steps=cache.back().next;
        steps.assign(N,-1);
        vector<int> q={g};q.reserve(N);
#ifdef __wasi__
        steps[g]=0;
#else
        steps[g]=g;
#endif
        for(size_t at=0;at<q.size();++at){
            int j=q[at];
#ifdef __wasi__
            int8_t code=0;
#endif
            for(int step:{1,-1,W,-W,W+1,W-1,-W+1,-W-1}){
#ifdef __wasi__
                ++code;
#endif
                int k=j+step;
                if(!ok(k,d)||steps[k]>=0)continue;
                if(abs(step)!=1&&abs(step)!=W&&
                   (!ok(j+(step>0?W:-W),d)||!ok(j+(k%W-j%W),d)))continue;
#ifdef __wasi__
                steps[k]=code;
#else
                steps[k]=j;
#endif
                q.push_back(k);
            }
        }
    }
    V next(V p,V target,Domain d){
        if(d==Hover||d==Air)return target;
        int src=cell(p),g=cell(target);
        if(src==g)return target;
        if(!ok(src,d))return snap(p,d);
        if(colossal){
            if(regions[d][src]!=regions[d][g])return p;
            return routes[d].advance(*this,p,target);
        }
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
            cacheFlow(g,d);
            f=cache.end()-1;
        }
        int h=nextCell(*f,src);
        if(h<0)return p;
        for(int i=0;i<4&&h!=f->goal;++i){
            int k=nextCell(*f,h);V b=pos(k);
            if(!clear(p,b))break;
            h=k;
        }
        return h==g?target:pos(h);
    }
};
}
