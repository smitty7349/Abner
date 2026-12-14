#include "world.h"

namespace riven {
// Positive distances are land. Narrows and Divide use half-turn symmetry.
static float sound(V p){
    float u=p.x-96, z=p.z-60;
    float mid=7*sinf(u*.074f)-3*sinf(u*.17f);
    float half=20-5*cosf(u*.123f)+4*cosf(u*.22f);
    float v=min(z-mid+half+13*bell((u-45)/9),mid+half+13*bell((u+45)/9)-z);
    v=min(v,84-fabsf(u)-.021f*(z-mid)*(z-mid));
    float island=6.2f-len({.64f*u,z+.2f*u});
    return max(-v,island)+.47f*sinf(u*.86f)*cosf(z*.79f)+.28f*sinf(z*1.6f);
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

float Landscape::coast(V p)const{
    if(id==MapId::Sound)return sound(p);
    V q=(p-middle)/scale;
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
bool Landscape::reef(V p)const{
    V q=(p-middle)/scale;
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
    V q=(p-middle)/scale;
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
    float base=clamp(.22f+d*.23f,0.f,.84f)+clamp(d/6,0.f,1.f)*
        (.15f*sinf(p.x*.32f)*sinf(p.z*.31f)+.07f*cosf(p.z*.7f));
    if(d<5||id==MapId::Sound)return base;
    float lift=id==MapId::Badlands?3.55f:id==MapId::Divide?2.7f:1.8f;
    return base+relief(p)*clamp((d-5)*.16f,0.f,1.f)*lift;
}
Surface Landscape::surface(V p,float d)const{
    if(d<0)return d>-4.5f||reef(p)?Surface::Shoal:Surface::Water;
    V q=(p-middle)/scale;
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
