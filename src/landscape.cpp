#include "world.h"
#include "archipelago.h"

namespace riven {
// Two reversible bends reshape a layout without cutting its through routes.
// The central island, home building pads and harbor approaches stay fixed.
// A sine field along one axis moves the opposite axis. Its displacement
// falls to zero at both ends of the strip so neither edge can fold over.
static float bend(float x,float lo,float hi,float amount,bool inverse){
    if(x<=lo||x>=hi)return x;
    float t=(x-lo)/(hi-lo);
    // The inverse is the smaller root of t + amount*t*(1-t) = sample.
    if(inverse)t=2*t/(1+amount+sqrtf((1+amount)*(1+amount)-4*amount*t));
    else t+=amount*t*(1-t);
    return lo+(hi-lo)*t;
}
static V reshape(const Landscape& area,V q,bool inverse){
    // Duels have closer ore and flag sites, so stop before the outer belt.
    float limit=area.frontier()?48.f:38.f;
    if(!area.seed||fabsf(q.x)<=12||fabsf(q.x)>=limit)return q;
    uint32_t key=uint32_t(area.seed)*0x9e3779b9u;
    key^=key>>16;key*=0x85ebca6bu;
    float a=float(key&65535)*(2*pi/65536),b=float(key>>16)*(2*pi/65536);
    // Work on one bank for duels, one quadrant for four-way frontiers.
    float sx=q.x<0?-1.f:1.f,sz=area.frontier()?(q.z<0?-1.f:1.f):sx;
    float x=q.x*sx,z=q.z*sz;
    auto across=[&](){
        x=bend(x,12,limit,.56f*sinf(z*.092f+a),inverse);
    };
    auto along=[&](){
        float gain=sinf((x-12)*(pi/(limit-12)))*sinf(x*.143f+b);
        if(area.frontier())z=bend(z,0,60,.42f*gain,inverse);
        else z=bend(z,-60,60,.23f*gain,inverse);
    };
    if(inverse){along();across();}
    else{across();along();}
    return {x*sx,z*sz};
}
V Landscape::site(V p)const{
    return seed&&!colossal?middle+reshape(*this,(p-middle)/scale,true)*scale:p;
}
// Positive distances are land. Narrows and Divide use half-turn symmetry.
static float sound(V p,bool symmetric=false){
    float u=p.x-96, z=p.z-60;
    float mid=7*sinf(u*.074f)-3*sinf(u*.17f);
    float half=20-5*cosf(u*.123f)+4*cosf(u*.22f);
    float v=min(z-mid+half+13*bell((u-45)/9),mid+half+13*bell((u+45)/9)-z);
    v=min(v,84-fabsf(u)-.021f*(z-mid)*(z-mid));
    float island=6.2f-len({.64f*u,z+.2f*u});
    float edge=.47f*sinf(u*.86f)*cosf(z*.79f)+.28f*sinf(z*1.6f);
    return max(-v,island)+(symmetric?.39f*cosf(u*.86f+z*.79f):edge);
}

// Both frontier maps fold around the lake. A shoreline expressed in the
// folded coordinates leaves identical harbor approaches at all four homes.
static float frontierCoast(V q,bool delta){
    float x=fabsf(q.x),z=fabsf(q.z);
    float basin,isle;
    if(delta){
        // A main channel with three winding tidal fingers on each bank.
        float u=x+3.15f*sinf(.21f*z)*sinf(.049f*x);
        float width=15+4*cosf(.19f*u)+4*bell(u/12)+4*bell((u-66)/9);
        basin=min(width-z,84-u-.021f*z*z);
        for(auto branch:{V{18,43},V{32,30},V{51,28}}){
            float reach=branch.z-z;
            float bank=3.6f+.09f*reach-fabsf(u-branch.x);
            basin=max(basin,min(reach,bank));
        }
        isle=7.7f-len({.86f*x,z})+.46f*cosf(.74f*x)*cosf(.51f*z);
    }else{
        // Salt pans cut into a broad basin. A pair of opposing headlands
        // separates the central lake from the two smaller harbor pools.
        float width=17+11*bell(x/20)-7*bell((x-36)/8)+6*bell((x-64)/11);
        width+=1.7f*cosf(.24f*x)+.93f*cosf(.49f*x);
        basin=min(width-z,85-x-.024f*z*z);
        basin=max(basin,min(36-z,6.5f-fabsf(x+.31f*z-27)));
        basin=max(basin,min(26-z,4.9f-fabsf(x-.22f*z-44)));
        isle=8-max(x*.87f+z*.28f,z+x*.24f);
    }
    float shore=.33f*cosf(.88f*x+.71f*z)+.14f*sinf(1.76f*z-.94f*x);
    return max(-basin,isle)+shore;
}

// Design each navigable waterway in a 192 x 120 reference frame. A duel
// rotates the west bank onto the east. A frontier reflects one quadrant so
// even the third and fourth players have matching harbors and approaches.
static V folded(const Landscape& map,V q){
    if(map.frontier())return {fabsf(q.x),fabsf(q.z)};
    return {fabsf(q.x),q.x>0?-q.z:q.z};
}
static float segment(V p,V a,V b){
    V line=b-a;
    return len(p-a-line*clamp(dot(p-a,line)/sq(line),0.f,1.f));
}
static float waterway(MapId id,V p){
    auto bay=[&](float x,float z,float w,float h){
        return (1-len({(p.x-x)/w,(p.z-z)/h}))*min(w,h);
    };
    auto cut=[&](V a,V b,float width){return width-segment(p,a,b);};
    auto dock=[&](float x,float z,float w,float h){
        return min(w-fabsf(p.x-x),h-fabsf(p.z-z));
    };
    float x=p.x,z=p.z;
    switch(id){
    case MapId::Serpent:{
        float bend=13*sinf(x*.132f)-4*sinf(x*.26f);
        return max(min(81-x,10+3*cosf(x*.23f)-fabsf(z-bend)),bay(65,6,16,14));
    }
    case MapId::Icebreaker:
        return max({cut({0,0},{76,8},11),cut({20,1},{41,46},5),
                    cut({31,6},{64,-37},5),cut({55,10},{68,17},7),
                    cut({59,0},{83,-21},3.5f)});
    case MapId::Copper:
        return max({bay(0,0,28,29),bay(62,1,23,21),cut({11,6},{59,-6},5.3f),
                    cut({51,2},{36,27},5)});
    case MapId::Heron:
        return min(max({bay(0,0,52,21),bay(60,-4,26,25),cut({29,5},{43,31},4),
                        cut({24,13},{27,42},4),cut({68,-3},{60,-39},5)}),
                   segment(p,{33,-28},{46,-4})-6);
    case MapId::Quarry:
        return max({dock(0,0,28,17),dock(25,15,8,21),dock(43,7,22,6),
                    dock(65,0,15,20),dock(45,-11,13,16),dock(69,-27,6,7)});
    case MapId::Luna:
        return max({bay(0,0,43,44),cut({32,-7},{68,11},7),bay(67,9,14,12)});
    case MapId::Switchback:
        return max({cut({0,0},{22,-19},7),cut({22,-19},{39,25},6.5f),
                    cut({39,25},{53,-10},7),cut({53,-10},{72,13},9)});
    case MapId::Glass:
        return max({cut({0,0},{38,0},9),cut({19,0},{36,41},6),cut({33,1},{74,-31},8),
                    cut({33,-2},{66,11},8),cut({49,5},{47,24},4),bay(71,11,14,10),
                    cut({60,-19},{77,-10},4)});
    case MapId::Malachite:
        return min(max({bay(0,0,32,22),cut({14,-2},{57,-19},7),bay(59,-3,28,25)}),
                   min(segment(p,{45,28},{43,2}),segment(p,{43,2},{59,-4}))-6);
    case MapId::Thorn:{
        float teeth=fabsf(remainderf(x,23));
        return min(84-x,min(9+1.6f*teeth-z,30-1.75f*teeth+z));
    }
    case MapId::Compass:
        return max({cut({0,0},{0,42},9),cut({0,0},{74,0},12),bay(0,0,26,25),bay(63,0,16,20)});
    case MapId::Ember:
        return max({cut({0,0},{32,45},5.5f),cut({8,0},{79,9},8),cut({36,4},{51,24},4),
                    bay(68,0,14,17)});
    case MapId::Orchid:
        return max({bay(0,0,18,33),bay(21,15,13,19),bay(36,0,15,16),
                    bay(57,0,14,22),bay(72,4,12,10)});
    case MapId::White:
        return max({dock(0,0,28,28),dock(39,0,15,5),bay(68,0,22,20),
                    cut({12,18},{26,43},4),cut({41,0},{36,15},3.5f)});
    case MapId::Mirror:
        return max({bay(0,0,30,36),bay(64,0,22,21),cut({16,0},{60,0},6.5f),
                    cut({37,0},{49,27},4)});
    case MapId::Crown:
        return max({cut({0,0},{72,0},10),bay(65,0,16,20),
                    cut({15,6},{9,40},4),cut({21,7},{27,46},4),
                    cut({31,6},{35,23},3.2f),cut({40,5},{46,27},4),
                    cut({70,7},{83,25},4)});
    case MapId::Whale:
        return max({bay(0,0,22,15),dock(27,0,20,6),bay(52,0,21,24),
                    bay(76,0,12,14),cut({37,12},{19,39},6)});
    case MapId::Crescent:
        return max({10-fabsf(len({x,z+28})-52),bay(0,0,43,20),bay(63,0,18,21),
                    cut({33,15},{45,28},4)});
    case MapId::Foundry:
        return max({dock(0,0,80,8),dock(0,0,10,34),dock(25,13,7,26),
                    dock(46,8,5,17),dock(66,0,10,18)});
    case MapId::Starfall:
        return max({bay(0,0,24,21),cut({0,0},{0,43},5),cut({10,6},{30,40},6),
                    cut({0,0},{74,0},9),bay(63,0,16,19)});
    default:return 0;
    }
}
static float campaignCoast(const Landscape& map,V q){
    V p=folded(map,q);
    float x=p.x,z=p.z;
    float detail=.36f*cosf(.72f*x)*cosf(1.15f*z)+.19f*cosf(1.7f*x)*cosf(1.9f*z);
    // A continuous deep ring separates the central ferry destination from
    // the mainland. Both shore bases on the larger maps touch that ring.
    float basin=max(14.5f-len(p),waterway(map.id,p));
    float island=8.4f-len({x,1.12f*z});
    switch(map.biome()){
    case 1:island=8.4f-max(x+.25f*fabsf(z),fabsf(z)+.32f*x);break;
    case 2:island=8.5f-max(x+.46f*fabsf(z),fabsf(z)+.45f*x);break;
    case 3:island=8.4f-max(max(x,fabsf(z)),.72f*(x+fabsf(z)));break;
    case 4:island+=.55f*cosf(.61f*x)*cosf(.58f*z);break;
    }
    return max(island,-basin)+detail;
}

namespace archipelago {
// Keep the immutable chart cheap to sample both for the terrain mesh and
// for navigation. No per-frame island search or random generator state.
static float phase(const Landscape& map){
    uint32_t key=uint32_t(map.seed)*0x9e3779b9u+uint32_t(map.id)*0x85ebca6bu;
    return float(key>>16)*(2*pi/65536);
}
static float basin(MapId id,float x,float z){
    // The open basin, industrial basins and branching waterways have
    // different invasion fronts. All lead to an inlet below each HQ.
    switch(id){
    case MapId::Badlands:
        return max(min(73-x,18-z),min(31-x,59-z));
    case MapId::Delta:
        return max(64-z-fabsf(x-16-.32f*z)*2.8f,79-x-2.1f*fabsf(z-21-.19f*x));
    case MapId::Compass:
        return max(min(74-x,19-z),min(19-x,70-z));
    case MapId::Ember:
        return max(min(70-z,8-fabsf(x+.35f*z-45)),min(80-x,8-fabsf(z-.47f*x)));
    case MapId::Orchid:
        return max(30-len({x-13,z-31}),29-len({x-47,z-13}));
    case MapId::White:
        return max(min(76-x,10-fabsf(z-.26f*x)),min(67-z,8-fabsf(x+.54f*z-41)));
    case MapId::Mirror:
        return max(23-len({x-52,z-14}),22-len({x-15,z-40}));
    case MapId::Crown:
        return max(min(65-z,5-fabsf(x-.25f*z-11)),min(75-x,6-fabsf(z-35+.38f*x)));
    case MapId::Whale:
        return max(36-len({x-39,z-12}),min(66-z,11-fabsf(x-.46f*z)));
    case MapId::Crescent:
        return min(78-x,60-len({x*.7f,z-4})-12*cosf(x*.088f));
    case MapId::Foundry:
        return max(min(75-x,33-z),min(32-x,61-z));
    case MapId::Starfall:
        return max({min(67-z,8-x),min(79-x,9-z),min(65-z,8-fabsf(x-.51f*z))});
    default:return 0;
    }
}
static float shore(const Landscape& map,V p,bool onlyIslands){
    const Chart& route=chart(map.id);
    V q=(p-map.middle)/map.scale;
    float x=fabsf(q.x),z=fabsf(q.z),a=phase(map);
    // A slow bend for the mainland and small coves for the sheltered bays.
    float tide=sinf(.16f*x+.11f*z+a)+.57f*sinf(.39f*z-.23f*x+a);
    float edge=.63f*sinf(.51f*x+.32f*z+a)+.38f*cosf(.85f*z-.65f*x)
               +.21f*sinf(1.32f*x+.94f*z-a)+.13f*cosf(2.13f*z-1.89f*x+a);
    V d=V{x,z}-route.island;
    V r=route.radius;
    float outer=(1-len({(d.x+.28f*d.z)/r.x,d.z/r.z}))*min(r.x,r.z);
    float central=8.8f-len({.91f*x,1.08f*z});
    // The minor islands follow half-turn symmetry, offset from the axes
    // to stagger the approaches through the two main shipping channels.
    float west=6.2f-len({x-route.western,(q.x<0?q.z:-q.z)*1.22f-6});
    float north=5.8f-len({(q.z<0?q.x:-q.x)*.86f+4,z-route.northern});
    float islands=max({central,outer,west,north})+.76f*tide+edge;
    if(onlyIslands)return islands*map.scale;
    // Leave a continuous shipping lane around each island, including on
    // seeded charts. Keep the outer roads and all eight starting pads dry.
    float water=basin(map.id,x,z)+3.3f*tide;
    float reach=14+3.7f*cosf(a+.19f*x)+1.3f*tide;
    float channel=segment({x,z},{37,27},{64,42});
    water=max({water,46-len({x,z}),max(r.x,r.z)+9-len(d),
               route.western+11-x-1.2f*max(0.f,z-9),
               route.northern+12-z-1.2f*max(0.f,x-9),
               reach-channel,14-len({x-64,z-42}),14-len({x-22,z-42})});
    water=min({water,79-x+1.9f*sinf(.16f*z+a),70-z+2.5f*sinf(.13f*x-a),
               max(44-x,56-z),max(fabsf(x-22)-14,56-z)});
    return max(islands,edge-water)*map.scale;
}
static float roads(V q){
    // Two mainland trunk routes and a diagonal shortcut behind each home.
    float x=fabsf(q.x),z=fabsf(q.z);
    float east=86+2.5f*cosf(.115f*z)+.74f*cosf(.29f*z);
    float south=79+3.5f*cosf(.11f*x)+.9f*cosf(.47f*x);
    return min({fabsf(x-east),fabsf(z-south),segment({x+2*cosf(.21f*z),z},{85,48},{47,79}),
                segment({x,z+.64f*cosf(.49f*x)},{48,67},{74,66}),
                segment({x+2*sinf(.22f*z),z},{23,81},{23,44})});
}
static float hills(const Landscape& map,V q,float road){
    float x=fabsf(q.x),z=fabsf(q.z),a=phase(map);
    // Valleys around headquarters and the approach to each coastal town
    // stay broad and level. Outside them, two crossing ridge systems break
    // into terraces on salt maps and rolling spurs on the greener maps.
    float clear=min({road-1,dist({x,z},{66,66})-12,dist({x,z},{22,66})-12,dist({x,z},{48,67})-4});
    if(clear<=0)return 0;
    float u=.112f*x+.075f*z+.53f*cosf(.2f*z+a);
    float v=.137f*z-.052f*x+.43f*cosf(.29f*x-a);
    float wave=cosf(u+a)*sinf(v)+.37f*cosf(.38f*x-.28f*z+a)
               +.19f*sinf(.54f*z+.31f*x)+.09f*cosf(.89f*x-.57f*z);
    float h=clamp(.64f*wave+.27f,0.f,1.f);
    if(map.biome()==3)h=.64f*h+.36f*clamp(4*h-1.5f,0.f,1.f);
    return h*clamp(clear*.2f,0.f,1.f);
}
}
bool Landscape::island(V p)const{
    if(colossal)return archipelago::shore(*this,p,true)>0;
    return sq(p-middle)<145*scale*scale&&coast(p)>0;
}
float Landscape::coast(V p)const{
    if(colossal)return archipelago::shore(*this,p,false);
    if(id==MapId::Sound&&!seed)return sound(p);
    V q=reshape(*this,(p-middle)/scale,false);
    if(id==MapId::Sound)return sound(middle+q,true);
    if(id>=MapId::Serpent)return campaignCoast(*this,q)*scale;
    if(frontier())return frontierCoast(q,id==MapId::Delta)*scale;
    float x=q.x,z=q.z;
    float axis,half,spurA,spurB,end;
    if(id==MapId::Narrows){
        // A pair of headlands narrow both passages out of the central basin.
        axis=5*sinf(x*.084f)+2*sinf(x*.19f);
        half=22-13*bell((fabsf(x)-29)/10)+2*cosf(.22f*x);
        spurA=11*bell((x+53)/8);spurB=11*bell((x-53)/8);
        end=86-fabsf(x)-.025f*(z-axis)*(z-axis);
    }else{
        // Staggered fjords leave sheltered coves and pinch the long north road.
        axis=8*sinf(x*.095f)-3*sinf(x*.18f);
        half=16+4*cosf(x*.145f)+4*bell(x/18);
        spurA=23*bell((x-36)/8)+10*bell((x+52)/9);
        spurB=23*bell((x+36)/8)+10*bell((x-52)/9);
        end=89-fabsf(x)-.032f*(z-axis)*(z-axis);
    }
    float water=min(end,min(z-axis+half+spurA,axis+half+spurB-z));
    float isle=id==MapId::Narrows?6.2f-len({.72f*x,z-.21f*x}):
        6.3f-max(fabsf(x)*.68f+.34f*fabsf(z),fabsf(z)+.21f*fabsf(x));
    float edge=.38f*sinf(x*.91f)*sinf(z*.78f)+.17f*cosf(z*2.71f+x);
    return (max(-water,isle)+edge)*scale;
}
struct Crossing {
    float spine; // Height where the road meets the north/south meridian.
    V turn;      // Inland junction of each shore road.
    float ford;  // The spur meets the shallow bar here.
};
static const Crossing& crossing(MapId id){
    static constexpr Crossing routes[]={
        {31,{25,41},47}, {30,{38,51},26}, {39,{33,34},37}, {31,{32,49},53},
        {28,{34,42},42}, {51,{38,46},49}, {29,{36,42},29}, {36,{38,51},55},
        {34,{27,31},51}, {38,{49,40},23},
        {55,{26,34},32}, {32,{31,54},46}, {42,{34,39},32}, {35,{27,52},39},
        {47,{38,35},36}, {49,{26,54},37}, {27,{17,49},26}, {41,{42,39},41},
        {46,{36,48},51}, {54,{33,52},45}
    };
    static_assert(sizeof(routes)/sizeof(*routes)==mapCount-int(MapId::Serpent));
    return routes[int(id)-int(MapId::Serpent)];
}
static float campaignRoad(MapId id,V q){
    auto& r=crossing(id);
    V p{fabsf(q.x),fabsf(q.z)};
    float rim=90+1.1f*cosf(p.z*.24f);
    float route=min({segment(p,{0,r.spine},r.turn),segment(p,r.turn,{66,36}),
                     segment(p,r.turn,{r.ford,0}),segment(p,{66,36},{90,34}),
                     fabsf(p.x-rim)});
    return route;
}
bool Landscape::reef(V p)const{
    if(colossal){
        auto& route=archipelago::chart(id);
        V q=(p-middle)/scale;
        float x=fabsf(q.x),z=fabsf(q.z);
        // Submerged sandbars are passable to raiders, never to tanks.
        float at=z-route.island.z;
        return fabsf(q.x-3.5f*sinf(.18f*q.z))<1.18f+.29f*cosf(.21f*z)||
               fabsf(q.z+5.1f*sinf(q.x*1.57f/route.western)+1.6f*sinf(.24f*q.x))<1.15f||
               fabsf(x-route.island.x-4*sinf(.129f*at)-.9f*sinf(.34f*at))<1.17f;
    }
    V q=reshape(*this,(p-middle)/scale,false);
    if(id>=MapId::Serpent){
        auto& r=crossing(id);
        float z=fabsf(q.z);
        float x=fabsf(q.x);
        // A full central crossing reaches the island. The outer bars point
        // back towards each junction rather than cutting across at random.
        float bar=r.ford+(r.turn.x-r.ford)*min(1.f,z/r.turn.z);
        float bend=1.1f*cosf(z*.34f);
        return x<3.25f+.84f*cosf(z*.25f)||fabsf(x-bar-bend)<2.4f;
    }
    if(frontier()){
        float x=fabsf(q.x),z=fabsf(q.z);
        // A central bar reaches the island. Two more cross the outer channels.
        float bar=id==MapId::Delta?42.f:35.f;
        return x<3.9f+1.14f*cosf(.29f*z)||fabsf(x-bar-2*cosf(.37f*z))<2.8f;
    }
    float bend=1.45f*sinf(q.z*.23f)+.55f*sinf(q.z*.53f);
    if(fabsf(q.x-bend)<4.4f+.68f*cosf(q.z*.42f))return true;
    float bank=id==MapId::Narrows?29.f:58.f;
    return id!=MapId::Sound&&fabsf(fabsf(q.x+bend)-bank)<3.3f+.55f*cosf(q.z*.38f);
}
static float road(V q){
    // Two uneven lanes along the shores, connected by the outer passes.
    return min(fabsf(fabsf(q.z-4*sinf(q.x*.115f))-38),
               fabsf(fabsf(q.x+2*sinf(q.z*.15f))-90));
}
static float frontierRoad(V q,bool delta){
    // The caravan road bends above the longest inlet and joins the two
    // outer causeways. Spurs lead onto the banks above the reef crossings.
    float x=fabsf(q.x),z=fabsf(q.z);
    float route=36+1.8f*cosf(.18f*x)+(delta?14.f:9.f)*bell((x-18)/11);
    float ring=min(fabsf(z-route),fabsf(x-90-1.5f*cosf(.18f*z)));
    return min(ring,max(z-route,fabsf(x-39-2.8f*cosf(.14f*z))));
}
float Landscape::relief(V p)const{
    if(colossal){
        V q=(p-middle)/scale;
        return archipelago::hills(*this,q,archipelago::roads(q));
    }
    V q=reshape(*this,(p-middle)/scale,false);
    if(id>=MapId::Serpent){
        V v=folded(*this,q);
        float x=v.x,z=v.z;
        float angle=(crossing(id).ford-35)*.023f;
        float ridges=cosf((x-z*angle)*.27f)*cosf((z+x*angle)*.18f)
                    +.38f*cosf(x*.44f)*cosf(z*.39f);
        float height=clamp((ridges-.07f)*1.3f,0.f,1.f);
        if(biome()==3)height=.64f*height+.36f*clamp(6*height-3,0.f,1.f);
        float clearance=min((campaignRoad(id,q)-1.6f)*scale,dist({x,fabsf(z)},{66,36})*scale-20);
        return height*clamp(clearance*.16f,0.f,1.f);
    }
    if(frontier()){
        float x=fabsf(q.x),z=fabsf(q.z);
        bool delta=id==MapId::Delta;
        float roadMask=clamp((frontierRoad(q,delta)-1.3f)*.44f,0.f,1.f);
        float clearance=min(dist({x,z},{66,36})*scale-23,dist({x,z},{40,36})*scale-14);
        clearance=min(clearance,len(q)*scale-14);
        float flat=min(roadMask,clamp(clearance*.09f,0.f,1.f));
        float swell=cosf(.21f*x+.12f*z)*cosf(.31f*z-.13f*x)+.31f*cosf(.47f*x+.33f*z);
        if(delta)return flat*clamp((swell-.27f)*1.32f,0.f,1.f);
        // Wind-cut sandstone benches separated by gently sloped passes.
        float terrace=clamp((swell+.10f)*1.42f,0.f,1.f);
        return flat*(.55f*terrace+.24f*clamp(5*terrace-1,0.f,1.f)+.21f*clamp(5*terrace-3,0.f,1.f));
    }
    float rise=sinf(.13f*q.x+.065f*q.z)*sinf(.17f*q.z-.11f*q.x)+.43f*cosf(q.x*.24f+q.z*.3f);
    float amount=clamp((rise-.22f)*1.28f,0.f,1.f);
    float flat=clamp((road(q)-2.6f)*.4f,0.f,1.f);
    float nearBase=min(dist(p,home(0)),dist(p,home(1)));
    return amount*flat*clamp((nearBase-18)/8.f,0.f,1.f);
}
float Landscape::height(V p)const{
    float d=coast(p);
    if(colossal){
        if(d<=0)return 0;
        float beach=clamp(d/9,0.f,1.f);
        float ground=beach*(.88f+.08f*sinf(p.x*.22f)*cosf(p.z*.23f));
        float inland=clamp((d-6)/30,0.f,1.f);
        float crest=biome()==2?11.f:biome()==4?7.f:9.f;
        return ground+crest*inland*relief(p);
    }
    float base=clamp(.22f+d*.23f,0.f,.84f)+clamp(d/6,0.f,1.f)*
        (.15f*sinf(p.x*.32f)*sinf(p.z*.31f)+.07f*cosf(p.z*.7f));
    if(d<5||(id==MapId::Sound&&!seed))return base;
    float lift=biome()==3?3.55f:biome()==2?2.7f:1.8f;
    return base+relief(p)*clamp((d-5)*.16f,0.f,1.f)*lift;
}
Surface Landscape::surface(V p,float d)const{
    if(d<0)return d>-4.5f||reef(p)?Surface::Shoal:Surface::Water;
    if(colossal){
        V q=(p-middle)/scale;
        float road=archipelago::roads(q);
        if(d>3&&road<.76f)return Surface::Road;
        if(d>16&&archipelago::hills(*this,q,road)>.51f)return Surface::Ridge;
        if(d>2&&d<(biome()==4?15.f:9.f)+4*cosf(.27f*fabsf(q.x)-.35f*fabsf(q.z)))return bank();
        return Surface::Plain;
    }
    V q=reshape(*this,(p-middle)/scale,false);
    if(id>=MapId::Serpent){
        if(d>1.6f&&campaignRoad(id,q)<1.65f)return Surface::Road;
        if(d>8&&relief(p)>.42f)return Surface::Ridge;
        float pools=cosf(q.x*.37f)*cosf(q.z*.25f);
        if(d>1.4f&&d<(biome()==4?12.f:7.f)+4*pools)return bank();
        return Surface::Plain;
    }
    if(frontier()){
        bool delta=id==MapId::Delta;
        if(d>1.6f&&frontierRoad(q,delta)*scale<3.3f)return Surface::Road;
        if(d>8&&relief(p)>.42f)return Surface::Ridge;
        float pools=cosf(fabsf(q.x)*.39f-fabsf(q.z)*.24f);
        if(d>1.6f&&d<(delta?12.f:7.f)+3*pools)return delta?Surface::Reeds:Surface::Salt;
        return Surface::Plain;
    }
    if(d>1.6f&&road(q)<2.35f)return Surface::Road;
    if(d>8&&relief(p)>.42f)return Surface::Ridge;
    if(d>1.7f&&d<7.6f&&cosf(q.x*.21f-q.z*.14f)>-.28f)return Surface::Marsh;
    return Surface::Plain;
}
}
