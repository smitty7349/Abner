#pragma once
#include "flagship_mesh.h"

namespace riven::flagship_mesh {
// Use the flagship solids and paint library so these models share the terrain
// lighting, owner colors, skins, construction pass and real-time shadows.
struct Reinforcements : Mesh {
    // The tens digit of a vertex tag selects an articulation in world.hlsl.
    // Mark the complete assembly, including fasteners and painted surfaces.
    void articulate(size_t start,int motion){
        for(size_t i=start;i<vertices.size();++i)vertices[i].tag+=10.f*motion;
    }
    void panel(float side,Paint m,float y,float thickness,V a,V b,V c,V d){
        std::array<V,4> outline={a,b,c,d};
        if(side<0){
            for(auto& p:outline)p.x=-p.x;
            std::reverse(outline.begin(),outline.end());
        }
        solid(m,{0,y,0},outline,thickness);
    }
    void treads(float x,float z,float w,float depth){
        plate(ink,{x,-.055f,z},w,depth,.61f,.19f);
        for(int i=-1;i<=1;++i)
            collar(track,{x-w*.55f,.28f,z+i*depth*.32f},.27f,w*1.1f,1,Across);
        plate(alloy,{x,.55f,z},w*1.17f,depth+.11f,.34f,.19f,.76f);
        plate(team,{x,.89f,z},w*.81f,depth*.76f,.055f,.1f);
        plate(light,{x,.61f,z-depth*.5f-.04f},w*.64f,.08f,.11f);
    }
    void vanguard(){
        // Broad power fists, reverse-jointed legs and two exposed jump packs.
        plate(ink,{0,1.17f,.16f},1.67f,1.25f,.61f,.29f);
        plate(steel,{0,1.68f,0},1.74f,1.39f,1.03f,.35f,1.19f,{0,-.17f});
        plate(team,{0,2.69f,-.16f},2.07f,1.61f,.26f,.42f,.78f);
        plate(ink,{0,2.58f,-.62f},1.11f,1.16f,.67f,.25f,.7f);
        plate(plasma,{0,3.01f,-1.12f},.81f,.13f,.12f);
        plate(hull,{0,3.25f,-.6f},.81f,.83f,.14f,.16f,.76f);
        for(float s:{-1.f,1.f}){
            auto leg=vertices.size();
            plate(track,{s*.65f,0,-.12f},.82f,1.27f,.31f,.16f,.84f);
            plate(alloy,{s*.65f,.29f,0},.63f,.77f,.64f,.11f,.81f,{0,-.33f});
            plate(steel,{s*.65f,.88f,-.33f},.58f,.71f,.61f,.11f,.92f,{0,.65f});
            articulate(leg,5);
            collar(track,{s*.71f,1.38f,.87f},.38f,1.42f,1.25f);
            collar(plasma,{s*.71f,1.21f,.87f},.24f,.18f,1.37f);
            collar(steel,{s*.71f,2.8f,.87f},.49f,.31f,.81f);
            collar(ink,{s*.71f,3.11f,.87f},.31f,.06f);
            plate(alloy,{s*1.36f,1.33f,-.64f},.7f,.96f,1.28f,.13f,1,{0,.59f});
            plate(team,{s*1.39f,2.35f,-.11f},1.05f,1.51f,.71f,.29f,.72f);
            plate(hull,{s*1.39f,3.06f,-.11f},.27f,1.02f,.05f);
            plate(track,{s*1.31f,1.04f,-1.23f},.91f,1.44f,.79f,.22f);
            for(int i=-1;i<=1;++i)
                plate(steel,{s*1.31f+i*.26f,1.18f,-1.79f},.22f,.56f,.79f,.05f,.86f);
            plate(plasma,{s*1.31f,1.83f,-1.12f},.63f,.13f,.06f);
        }
    }
    void mole(){
        // A wide stepped cutting head, with four strips of offset teeth.
        plate(track,{0,.13f,.36f},1.66f,2.47f,.87f,.23f);
        plate(steel,{0,.96f,.37f},1.67f,2.34f,.62f,.37f,.56f,{0,.31f});
        plate(team,{0,1.58f,.68f},.83f,1.25f,.065f);
        plate(amber,{0,1.6f,.11f},.56f,.13f,.09f);
        for(float s:{-1.f,1.f})treads(.96f*s,.42f,.63f,2.63f);
        collar(ink,{0,.82f,-1.07f},.89f,.45f,1,Aft);
        auto head=vertices.size();
        for(int i=0;i<4;++i){
            float z=-1.4f-i*.34f,r=.85f-i*.19f;
            collar(i%2?track:alloy,{0,.82f,z},r-.23f,.35f,r/(r-.23f),Aft);
            for(int j=0;j<4;++j){
                V p=unit(i*.31f+j*pi*.5f)*(r-.08f);
                collar(i%2?hull:steel,{p.z,.82f+p.x,z+.06f},.059f,.22f,2.43f,Aft);
            }
        }
        articulate(head,6);
    }
    void salvager(){
        // Split lifting jaws and a rear scrap hopper with an amber work beacon.
        plate(track,{0,.17f,0},1.84f,3.13f,.56f,.24f);
        plate(steel,{0,.71f,.69f},1.78f,1.52f,.46f,.17f,1.1f);
        plate(ink,{0,1.17f,.69f},1.55f,1.24f,.06f);
        for(int i=-2;i<=2;++i)plate(alloy,{0,1.23f,.69f+i*.22f},1.36f,.12f,.05f);
        plate(hull,{0,.7f,-.77f},1.41f,1.22f,.87f,.26f,.69f,{0,.18f});
        plate(glass,{0,1.19f,-.99f},1.08f,.77f,.31f,.18f,.76f,{0,.29f});
        collar(amber,{0,1.57f,-.45f},.14f,.2f);
        for(float s:{-1.f,1.f}){
            treads(s*1.13f,.18f,.58f,2.93f);
            collar(ink,{s*.96f-.21f,1.05f,-1.05f},.34f,.42f,1,Across);
            plate(team,{s*1.03f,.54f,-2.01f},.32f,.69f,.79f,.09f,1,{0,.91f});
            plate(steel,{s*.99f,.22f,-2.11f},.42f,.66f,.43f);
            panel(s,alloy,.14f,.29f,{.39f,-2.66f},{1.16f,-2.34f},{1.16f,-1.97f},{.39f,-2.41f});
            plate(amber,{s*.52f,.43f,-2.47f},.22f,.17f,.055f);
        }
    }
    void fortress(){
        plate(ink,{0,.14f,0},4.15f,4.98f,1.11f,.71f);
        plate(steel,{0,1.22f,0},4.74f,5.17f,.74f,.6f,.78f);
        for(float s:{-1.f,1.f}){
            for(float z:{-1.3f,1.3f}){
                treads(s*2.03f,z,1.18f,2.36f);
                auto jack=vertices.size();
                plate(track,{s*2.21f,.14f,z},.84f,1.73f,1.34f,.22f);
                plate(team,{s*2.21f,1.48f,z},1.02f,1.94f,.64f,.21f,.71f);
                plate(hull,{s*2.25f,2.12f,z},.27f,1.07f,.09f);
                articulate(jack,7);
            }
            // Rear flak blisters.
            collar(track,{s*1.31f,1.91f,1.53f},.59f,.42f,.74f);
            collar(team,{s*1.31f,2.33f,1.53f},.41f,.22f,.81f);
            for(float x:{1.18f,1.44f})
                plate(ink,{s*x,2.42f,1.33f},.19f,.22f,.82f,.04f,.83f,{0,-.73f});
        }
        collar(alloy,{0,1.94f,-.56f},1.36f,.47f,.92f);
        plate(track,{0,2.4f,-.56f},2.56f,2.27f,.81f,.37f,.82f);
        plate(team,{0,3.21f,-.56f},2.13f,1.89f,.11f,.31f);
        vents(0,3.32f,-.31f,1.23f);
        collar(alloy,{0,2.75f,-3.5f},.26f,2.22f,1.68f,Aft);
        collar(hull,{0,2.75f,-4.13f},.34f,.7f,1,Aft);
        collar(ink,{0,2.75f,-4.16f},.24f,.04f,1,Aft);
        collar(steel,{0,1.89f,1.56f},.73f,.62f,.86f);
        collar(plasma,{0,2.51f,1.56f},.55f,.25f,.7f);
    }
    // Submerged pressure hulls taper toward both ends. Keep a narrow band of
    // the sponsons visible above water while the centerline stays prominent.
    void pressureHull(float x,float radius,float depth){
        float z=depth*.29f;
        collar(track,{x,0,-z},radius,2*z,1,Aft);
        collar(ink,{x,0,-depth*.5f},radius*.29f,depth*.21f,1/.29f,Aft);
        collar(ink,{x,0,z},radius,depth*.21f,.44f,Aft);
        collar(team,{x,0,z-.16f},radius*1.04f,.25f,1,Aft);
        collar(plasma,{x,0,depth*.5f},radius*.28f,.06f,1,Aft);
    }
    void kraken(){
        // A heavy central spine flanked by four forward launch tubes.
        pressureHull(0,.91f,6.86f);
        plate(alloy,{0,.66f,.17f},1.12f,3.75f,.57f,.39f,.72f,{0,.59f});
        plate(team,{0,1.23f,.76f},.56f,2.35f,.11f,.19f,.7f);
        for(float s:{-1.f,1.f}){
            panel(s,track,.07f,.26f,{.52f,-2.06f},{2.44f,-1.11f},{2.44f,1.53f},{.52f,2.18f});
            panel(s,team,.11f,.17f,{.12f,2.01f},{1.64f,2.62f},{1.52f,3.12f},{.14f,2.83f});
            for(int i=0;i<2;++i){
                float x=s*(1.21f+.83f*i),z=-2.73f+i*.92f;
                collar(ink,{x,.17f,z},.43f,4.36f-.77f*i,1,Aft);
                collar(alloy,{x,.17f,z+.11f},.49f,3.21f-.77f*i,1,Aft);
                collar(team,{x,.17f,z+.35f},.53f,.62f,1,Aft);
                collar(plasma,{x,.17f,z-.02f},.28f,.04f,1,Aft);
                plate(track,{x,.62f,z+1.64f},.53f,1.11f,.12f);
            }
        }
    }
    void ghost(){
        // Forked stern and a rotating sensor bridge in a black radome.
        pressureHull(0,.57f,4.81f);
        for(float s:{-1.f,1.f}){
            panel(s,ink,.06f,.19f,{.35f,-1.8f},{1.53f,-.69f},{1.47f,.67f},{.35f,1.56f});
            panel(s,team,.25f,.04f,{.62f,-1.49f},{1.49f,-.67f},{1.46f,-.36f},{.62f,-1.16f});
            panel(s,track,.03f,.24f,{.31f,.71f},{1.46f,.14f},{1.83f,2.42f},{.74f,1.91f});
            plate(team,{s*1.26f,.26f,1.44f},.22f,1.23f,.52f,.07f,.46f,{s*.32f,.32f});
            plate(plasma,{s*1.57f,.78f,1.76f},.09f,.45f,.05f);
        }
        collar(alloy,{0,.39f,0},.81f,.31f,.93f);
        collar(plasma,{0,.7f,0},.71f,.06f);
        collar(ink,{0,.76f,0},.74f,.21f,.68f);
        auto sensor=vertices.size();
        plate(steel,{0,.97f,0},1.21f,.26f,.25f,.12f);
        plate(team,{0,1.22f,0},1.06f,.24f,.05f);
        articulate(sensor,1);
    }
    void landingShip(){
        // Low center well fits two files of four cargo units. The entire bow
        // gate folds down from a single hinge on the forward edge of the deck.
        plate(ink,{0,-.22f,0},4.73f,7.11f,.73f,.68f);
        plate(alloy,{0,.51f,0},4.56f,6.94f,.21f,.53f);
        for(int i=0;i<4;++i)plate(steel,{0,.72f,-2.78f+1.28f*i},2.42f,.08f,.03f);
        for(float s:{-1.f,1.f}){
            plate(steel,{s*1.88f,.41f,.07f},1.35f,7.41f,.93f,.43f,.87f);
            plate(team,{s*1.88f,1.34f,.07f},1.11f,6.91f,.17f,.36f);
            vents(s*1.88f,1.51f,2.63f,.81f);
            for(float z:{-2.58f,0.f}){
                collar(track,{s*1.88f,1.51f,z},.54f,.33f,.78f);
                plate(hull,{s*1.88f,1.84f,z},.81f,.89f,.31f,.18f,.76f);
                collar(ink,{s*1.88f,1.95f,z-1.07f},.087f,.76f,1.3f,Aft);
            }
            plate(amber,{s*1.89f,1.16f,-3.69f},.61f,.13f,.11f);
        }
        plate(steel,{0,.72f,2.61f},2.89f,1.91f,1.02f,.33f,.74f);
        plate(glass,{0,1.74f,2.61f},2.21f,1.41f,.39f,.26f);
        plate(hull,{0,2.13f,2.61f},2.36f,1.5f,.16f,.23f);
        plate(team,{0,2.29f,2.61f},1.29f,1.28f,.05f);
        auto ramp=vertices.size();
        plate(steel,{0,.72f,-3.45f},2.69f,.29f,1.78f,.08f,1);
        for(float s:{-1.f,1.f})
            plate(team,{s*.98f,.72f,-3.45f},.32f,.34f,1.78f,.04f,1);
        for(int i=0;i<5;++i)
            plate(ink,{0,.92f+.3f*i,-3.29f},1.35f,.08f,.09f);
        articulate(ramp,8);
    }
    void sweeper(){
        // Wide boom takes the first contact. Two ducted pods keep it afloat.
        plate(alloy,{0,.19f,.27f},1.71f,2.41f,.71f,.37f,.72f);
        plate(hull,{0,.9f,.27f},1.17f,1.63f,.41f,.31f,.69f);
        plate(glass,{0,1.08f,-.37f},.8f,.43f,.21f);
        collar(amber,{0,1.31f,.49f},.15f,.19f);
        for(float s:{-1.f,1.f}){
            plate(team,{s*.95f,.11f,.24f},.71f,2.44f,.55f,.3f);
            for(float z:{-.43f,.91f}){
                collar(ink,{s*.95f,.66f,z},.31f,.09f);
                collar(steel,{s*.95f,.75f,z},.17f,.07f);
            }
            panel(s,alloy,.41f,.27f,{1.08f,-1.77f},{1.31f,-1.61f},{.6f,-.34f},{.31f,-.51f});
            collar(track,{s*1.09f,.32f,-1.73f},.48f,.37f,.86f);
            collar(amber,{s*1.09f,.69f,-1.73f},.33f,.06f);
            collar(ink,{s*1.09f,.75f,-1.73f},.22f,.06f);
        }
        plate(steel,{0,.26f,-1.73f},2.08f,.29f,.24f);
        plate(light,{0,.35f,-1.88f},1.73f,.08f,.13f);
    }
    void phantom(){
        // A split delta with a black glass knife-edge nose and recessed nozzles.
        for(float s:{-1.f,1.f}){
            panel(s,ink,.11f,.22f,{0,-2.66f},{2.27f,.73f},{1.98f,1.56f},{0,.81f});
            panel(s,track,.33f,.07f,{0,-2.58f},{2.23f,.77f},{1.96f,1.42f},{0,.59f});
            panel(s,team,.4f,.04f,{.38f,-1.94f},{2.21f,.79f},{2.12f,1.01f},{.51f,-1.24f});
            panel(s,ink,.11f,.21f,{.87f,.51f},{1.35f,.76f},{1.16f,2.06f},{.54f,1.61f});
            plate(alloy,{s*.99f,.37f,.79f},.1f,1.34f,.69f,.04f,.58f,{s*.52f,.64f});
            plate(team,{s*1.51f,1.06f,1.43f},.08f,.77f,.06f,.03f);
            collar(ink,{s*.42f,.37f,-.36f},.28f,1.96f,.81f,Aft);
            collar(plasma,{s*.42f,.37f,1.6f},.18f,.07f,1,Aft);
        }
        plate(track,{0,.28f,-.55f},.84f,3.84f,.43f,.4f,.42f,{0,.21f});
        plate(glass,{0,.56f,-1.06f},.52f,1.32f,.39f,.24f,.47f,{0,.26f});
        plate(team,{0,.71f,.47f},.16f,1.04f,.05f);
    }
    void valkyrie(){
        // Pale rescue pod with a team-colored aid cross and four vector fans.
        plate(track,{0,-.12f,-.21f},1.81f,4.52f,.71f,.61f);
        plate(hull,{0,.58f,-.21f},1.81f,4.4f,.89f,.53f,.72f,{0,.31f});
        plate(glass,{0,.52f,-1.84f},1.51f,1.56f,.87f,.43f,.74f,{0,.62f});
        plate(team,{0,1.47f,-.01f},.41f,1.26f,.06f);
        plate(team,{0,1.47f,-.01f},1.21f,.43f,.07f);
        plate(amber,{0,1.47f,1.18f},.77f,.16f,.06f);
        for(float s:{-1.f,1.f}){
            plate(steel,{s*1.41f,.23f,.18f},1.6f,3.16f,.34f,.34f);
            plate(team,{s*1.19f,.56f,.37f},.41f,2.78f,.32f);
            plate(hull,{s*1.19f,.86f,1.46f},.22f,1.33f,.89f,.08f,.52f,{s*.21f,.76f});
            for(float z:{-1.03f,1.31f}){
                float x=s*2.16f;
                collar(track,{x,-.13f,z},.61f,.55f,1.34f);
                collar(team,{x,.42f,z},.84f,.29f,.93f);
                collar(ink,{x,.71f,z},.62f,.08f);
                collar(steel,{x,.79f,z},.37f,.09f,.71f);
                collar(light,{x,.88f,z},.16f,.04f);
                collar(plasma,{x,-.18f,z},.39f,.07f);
            }
        }
    }
    void swarm(){
        // Two racks of six cells flank a narrow forward command gondola.
        plate(track,{0,.04f,0},5.84f,3.93f,.46f,.93f);
        plate(steel,{0,.36f,-.53f},1.79f,5.83f,.86f,.76f,.68f);
        plate(glass,{0,.91f,-2.19f},1.26f,2.14f,.61f,.54f,.57f,{0,.48f});
        plate(team,{0,1.22f,.47f},.78f,2.66f,.12f);
        for(float s:{-1.f,1.f}){
            float x=s*1.94f;
            plate(alloy,{x,.47f,.12f},2.39f,4.81f,.52f,.48f);
            plate(team,{x,.99f,.12f},2.25f,4.51f,.09f,.44f);
            for(int j=0;j<6;++j){
                float bx=x+s*(j%2-.5f)*1.02f,z=.14f+(j/2-1)*1.33f;
                collar(ink,{bx,1.08f,z},.47f,.09f);
                collar(steel,{bx,1.17f,z},.36f,.11f,.81f);
                plate(plasma,{bx,1.28f,z},.15f,.41f,.04f);
            }
            collar(track,{s*3.24f,.46f,-1.87f},.46f,4.68f,1,Aft);
            collar(hull,{s*3.24f,.46f,1.29f},.53f,.96f,.9f,Aft);
            collar(plasma,{s*3.24f,.46f,2.81f},.34f,.13f,.91f,Aft);
        }
    }
    void eclipse(){
        // Suspended orbital lens and rotating segmented focus ring. The open
        // aperture and paired panel arrays read separately even at night.
        for(float s:{-1.f,1.f}){
            plate(track,{s*2.07f,.11f,0},3.57f,.94f,.42f,.24f);
            plate(steel,{s*3.1f,.51f,0},1.67f,5.24f,.27f,.27f);
            for(int i=-2;i<=2;++i){
                float z=i*.98f;
                plate(ink,{s*3.1f,.78f,z},1.52f,.92f,.08f);
                for(float offset:{-.36f,.36f})
                    plate(glass,{s*3.1f+offset,.86f,z},.64f,.83f,.04f);
            }
            plate(team,{s*2.29f,.69f,0},.32f,4.74f,.39f);
            plate(amber,{s*2.29f,1.08f,-1.93f},.18f,.36f,.09f);
        }
        collar(alloy,{0,-.48f,0},.54f,1.47f,1.56f);
        collar(plasma,{0,-.61f,0},.47f,.13f);
        collar(team,{0,.99f,0},.87f,.28f,.79f);
        collar(ink,{0,1.27f,0},.61f,.19f,.87f);
        collar(plasma,{0,1.46f,0},.42f,.31f,.56f);
        auto crown=vertices.size();
        for(int i=0;i<12;++i){
            V a=unit(i*pi/6.f),b=unit((i+.93f)*pi/6.f);
            panel(1,i%3?steel:team,.57f,.63f,a*1.27f,a*2,b*2,b*1.27f);
            panel(1,plasma,1.2f,.06f,a*1.27f,a*1.43f,b*1.43f,b*1.27f);
        }
        articulate(crown,2);
    }
};
}
