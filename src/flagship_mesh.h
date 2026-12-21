#pragma once
#include "app.h"

// Local coordinates match the exported roster: +Y is up, -Z is forward.
// Bake both silhouettes once per map into the same solid and shadow passes.
namespace riven::flagship_mesh {
struct Paint {float r,g,b,tag=0;};
constexpr Paint ink{.010f,.024f,.051f},track{.026f,.061f,.10f},alloy{.093f,.14f,.19f};
constexpr Paint steel{.26f,.40f,.47f},hull{.43f,.50f,.56f},glass{.004f,.087f,.14f};
constexpr Paint team{0,0,0,1},light{0,0,0,2},plasma{0,0,0,4},amber{0,0,0,5};

struct Mesh {
    struct Point {float x,y,z;};
    vector<Vertex> vertices;

    void face(Paint m,Point a,Point b,Point c){
        Point u{b.x-a.x,b.y-a.y,b.z-a.z},v{c.x-a.x,c.y-a.y,c.z-a.z};
        float x=u.y*v.z-u.z*v.y,y=u.z*v.x-u.x*v.z,z=u.x*v.y-u.y*v.x;
        float length=sqrtf(x*x+y*y+z*z);
        if(length<.000001f)return;
        for(auto p:{a,b,c})vertices.push_back({p.x,p.y,p.z,x/length,y/length,z/length,m.r,m.g,m.b,m.tag});
    }
    enum Axis {Up,Across,Aft};
    template<size_t N>
    void solid(Paint m,Point base,const std::array<V,N>& ring,float height,float taper=1,V rake={},Axis axis=Up){
        auto point=[&](V p,float y){
            if(axis==Across)return Point{base.x+y,base.y+p.z,base.z+p.x};
            if(axis==Aft)return Point{base.x+p.z,base.y+p.x,base.z+y};
            return Point{base.x+p.x,base.y+y,base.z+p.z};
        };
        std::array<Point,N> lo,hi;
        for(size_t i=0;i<N;++i){
            lo[i]=point(ring[i],0);
            hi[i]=point(ring[i]*taper+rake,height);
        }
        for(size_t i=0;i<N;++i){
            size_t j=(i+1)%N;
            face(m,lo[i],hi[i],hi[j]);face(m,lo[i],hi[j],lo[j]);
            if(i&&j){face(m,lo[0],lo[i],lo[j]);face(m,hi[0],hi[j],hi[i]);}
        }
    }
    void plate(Paint m,Point p,float width,float depth,float height,float bevel=.1f,float taper=.93f,V rake={}){
        float w=width*.5f,d=depth*.5f,c=min(bevel,min(w,d)*.8f);
        std::array<V,8> ring={{{c-w,-d},{w-c,-d},{w,c-d},{w,d-c},{w-c,d},{c-w,d},{-w,d-c},{-w,c-d}}};
        solid(m,p,ring,height,taper,rake);
    }
    void collar(Paint m,Point p,float radius,float depth,float taper=1,Axis axis=Up){
        std::array<V,12> ring;
        for(size_t i=0;i<ring.size();++i)ring[i]=unit((float(i)+.5f)*pi/6)*radius;
        solid(m,p,ring,depth,taper,{},axis);
    }
    void vents(float x,float y,float z,float width){
        plate(ink,{x,y,z},width,.96f,.05f);
        for(int i=-2;i<=2;++i)plate(steel,{x,y+.05f,z+.16f*i},width*.76f,.068f,.045f);
    }

    void crawler(){
        // Six independent tread blocks connected by a low armored chassis.
        plate(ink,{0,.27f,0},6.4f,7.6f,1.04f,.79f);
        plate(alloy,{0,1.29f,0},5.8f,8.02f,.68f,.75f,.84f);
        plate(track,{0,1.97f,0},4.24f,6.79f,.23f,.48f);
        for(float s:{-1.f,1.f}){
            float x=s*2.92f;
            for(float z:{-2.89f,0.f,2.89f}){
                plate(ink,{x,-.16f,z},1.54f,2.63f,1.32f,.36f);
                for(float offset:{-.79f,0.f,.79f}){
                    collar(track,{x+s*.74f-.12f,.52f,z+offset},.39f,.24f,1,Across);
                    collar(steel,{x+s*.85f-.07f,.52f,z+offset},.24f,.14f,1,Across);
                }
                plate(alloy,{x,1.14f,z},1.78f,2.71f,.77f,.29f,.78f);
                plate(team,{x+s*.51f,1.41f,z},.68f,2.25f,.57f,.19f,.72f);
                plate(hull,{x-s*.20f,1.91f,z},.73f,1.9f,.11f,.15f);
                vents(x-s*.20f,2.02f,z+.24f,.58f);
            }
            plate(light,{x,1.23f,-4.18f},.93f,.16f,.19f);
            plate(amber,{x,1.2f,4.18f},.73f,.14f,.17f);
            // Projecting shoulders frame a low, recessed prow.
            plate(ink,{s*1.12f,1.8f,-2.21f},1.54f,4.21f,.85f,.42f);
            plate(team,{s*1.12f,2.61f,-2.24f},1.43f,3.83f,.48f,.39f,.71f);
            plate(hull,{s*1.12f,3.08f,-2.75f},.73f,1.92f,.09f,.21f);
            plate(track,{s*1.12f,2.08f,-4.34f},.89f,.28f,.52f);
            plate(plasma,{s*1.12f,2.19f,-4.49f},.57f,.06f,.21f);
        }
        // Stepped command citadel, continuous window band and scanner crown.
        plate(alloy,{0,2.18f,.89f},4.09f,4.21f,.89f,.75f,.81f);
        plate(team,{0,3.07f,.89f},3.36f,3.47f,.27f,.63f);
        plate(ink,{0,3.34f,.89f},2.9f,2.92f,.18f,.57f);
        plate(glass,{0,3.52f,.89f},2.76f,2.69f,.49f,.51f,.84f);
        plate(light,{0,3.64f,-.43f},1.56f,.11f,.08f);
        plate(hull,{0,4.01f,.89f},2.75f,2.67f,.24f,.53f,.87f);
        collar(track,{0,4.25f,.89f},.83f,.26f,.81f);
        collar(team,{0,4.51f,.89f},.69f,.11f);
        collar(alloy,{0,4.62f,.89f},.48f,.15f,.7f);
        for(float s:{-1.f,1.f}){
            vents(s*.96f,4.25f,.73f,.3f);
            collar(ink,{s*.85f,4.23f,1.48f},.099f,.88f,.61f);
            collar(amber,{s*.85f,5.11f,1.48f},.074f,.13f);
        }
    }

    void wing(){
        // Cranked leading edges and split trailing panels leave four pods
        // exposed in plan view. Reverse the port winding for the same lighting.
        for(float s:{-1.f,1.f}){
            auto panel=[&](Paint m,float y,float h,V a,V b,V c,V d){
                std::array<V,4> ring={a,b,c,d};
                if(s<0){
                    for(auto& p:ring)p.x=-p.x;
                    std::reverse(ring.begin(),ring.end());
                }
                solid(m,{0,y,0},ring,h);
            };
            panel(track,.04f,.44f,{0,-3.81f},{3.55f,-.91f},{3.55f,1.37f},{0,2.61f});
            panel(alloy,.48f,.13f,{0,-3.67f},{3.55f,-.79f},{3.55f,1.29f},{0,2.42f});
            panel(team,.61f,.05f,{0,-3.47f},{3.55f,-.59f},{3.55f,-.1f},{0,-2.73f});
            panel(track,.08f,.35f,{3.51f,-.94f},{6.35f,2.52f},{6.03f,3.55f},{3.51f,1.39f});
            panel(steel,.43f,.1f,{3.53f,-.76f},{6.25f,2.57f},{6.01f,3.39f},{3.53f,1.32f});
            panel(team,.53f,.055f,{3.53f,-.62f},{6.23f,2.63f},{6.03f,3.27f},{3.53f,-.09f});
            panel(hull,.61f,.045f,{.64f,-1.81f},{1.62f,-.91f},{1.48f,1.47f},{.71f,1.81f});
            for(int i=0;i<2;++i){
                float x=s*(2.13f+2.18f*i),z=.04f+1.5f*i;
                collar(ink,{x,.52f,z-1.85f},.73f,3.8f,1,Aft);
                collar(alloy,{x,.52f,z-1.49f},.84f,2.83f,.95f,Aft);
                collar(team,{x,.52f,z-1.71f},.87f,.72f,.98f,Aft);
                collar(track,{x,.52f,z-1.88f},.58f,.14f,1.09f,Aft);
                collar(steel,{x,.52f,z+1.38f},.79f,.42f,.98f,Aft);
                collar(plasma,{x,.52f,z+1.92f},.51f,.14f,.9f,Aft);
                plate(hull,{x,1.19f,z+.17f},.84f,1.94f,.19f,.17f);
                vents(x,1.38f,z+.18f,.64f);
                plate(plasma,{x,1.21f,z+1.57f},.53f,.18f,.11f);
            }
            plate(track,{s*1.18f,.63f,1.57f},.27f,1.56f,1.37f,.08f,.39f,{s*.52f,.89f});
            plate(team,{s*1.7f,2,2.46f},.12f,.64f,.17f,.04f,.85f,{s*.064f,.12f});
        }
        plate(ink,{0,-.19f,-.36f},1.9f,5.75f,.92f,.71f);
        plate(steel,{0,.73f,-.47f},1.76f,5.54f,.58f,.63f,.65f);
        plate(glass,{0,1.13f,-1.52f},1.39f,2.11f,.56f,.43f,.63f,{0,.24f});
        plate(ink,{0,1.69f,-1.11f},.94f,.081f,.067f);
        plate(team,{0,1.31f,.93f},1.05f,1.49f,.15f,.28f);
        vents(0,1.46f,.95f,.77f);
    }
};
}
