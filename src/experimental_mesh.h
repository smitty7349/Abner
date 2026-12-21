#pragma once
#include "flagship_mesh.h"

namespace riven::flagship_mesh {
// Mounted on the original ABN1 chassis in local space. The foundry, Bastion
// and Skyfall all carry twin power rails, armored collars and cyan emitters.
struct ExperimentalKit : Mesh {
    void foundry(){
        // Keep the centerline clear to see the next vehicle taking shape.
        for(float s:{-1.f,1.f}){
            float x=s*2.18f;
            for(float z:{-1.82f,1.82f}){
                plate(ink,{x,2.41f,z},1.21f,1.19f,.51f,.17f,.82f);
                plate(team,{x,2.9f,z},.97f,.94f,1.16f,.16f,.74f,{-.22f*s,0});
                plate(plasma,{x+s*.47f,2.92f,z},.09f,.31f,1.13f,.03f,1,{-.33f*s,0});
                plate(steel,{s*1.96f,4.01f,z},.96f,.96f,.29f,.17f);
                collar(ink,{s*1.96f,4.65f,z},.26f,.11f);
                collar(amber,{s*1.96f,4.76f,z},.17f,.15f,.76f);
            }
            float rail=s*1.96f;
            plate(track,{rail,4.24f,0},.87f,5.32f,.44f,.22f);
            plate(team,{rail,4.68f,0},.68f,5.22f,.09f);
            plate(plasma,{rail,4.77f,0},.21f,3.13f,.04f);
            for(float z:{-2.47f,2.47f})plate(hull,{rail,4.37f,z},.9f,.32f,.43f);
            for(int j=-1;j<=1;++j){
                float z=j*.83f;
                plate(alloy,{s*2.79f,1.92f,z},.86f,.71f,.94f,.13f,.71f);
                plate(team,{s*2.79f,2.86f,z},.58f,.5f,.14f);
            }
        }
        plate(steel,{0,4.17f,-1.54f},3.85f,.61f,.39f);
        plate(plasma,{0,4.29f,-1.2f},3.16f,.11f,.12f);
        plate(ink,{0,4.49f,-1.54f},1.4f,.98f,.31f,.2f);
        plate(team,{0,4.8f,-1.54f},1.24f,.83f,.15f,.16f);
        collar(alloy,{0,3.76f,-1.54f},.54f,.46f,1.16f);
        collar(plasma,{0,3.58f,-1.54f},.38f,.19f,1.17f);
    }

    void bastion(){
        // Paired shield capacitors sit proud of the thick tread skirts.
        for(float s:{-1.f,1.f}){
            float x=s*1.13f;
            for(int j=-1;j<=1;++j){
                float z=j*.96f;
                plate(track,{s*1.39f,.22f,z},.32f,.92f,.56f,.11f);
                plate(steel,{s*1.38f,.78f,z},.45f,.93f,.24f,.13f,.71f);
                plate(team,{s*1.55f,.31f,z},.055f,.67f,.28f);
            }
            plate(ink,{x,.87f,.06f},.62f,2.62f,.27f);
            plate(alloy,{x,1.14f,.04f},.6f,2.49f,.31f,.15f,.84f);
            plate(plasma,{x,1.45f,-.15f},.16f,1.51f,.06f);
            for(float z:{-.98f,1.03f}){
                collar(track,{x,1.41f,z},.31f,.22f);
                collar(plasma,{x,1.63f,z},.245f,.1f,.81f);
                collar(hull,{x,1.73f,z},.15f,.025f);
            }
            plate(team,{s*.66f,1.16f,.28f},.43f,1.47f,.47f,.14f,.69f);
            plate(steel,{s*.27f,1.18f,-1.49f},.17f,1.75f,.24f);
        }
        // Heavy muzzle brake with a recessed bore and two illuminated rails.
        plate(ink,{0,1.01f,-2.41f},.66f,.82f,.53f,.12f);
        plate(hull,{0,1.48f,-2.41f},.62f,.78f,.11f);
        collar(track,{0,1.26f,-2.91f},.26f,.21f,1,Aft);
        collar(plasma,{0,1.26f,-2.93f},.19f,.04f,1,Aft);
        collar(ink,{0,1.26f,-2.95f},.14f,.04f,1,Aft);
        for(float s:{-1.f,1.f})plate(plasma,{s*.22f,1.59f,-2.41f},.073f,.51f,.04f);
    }

    void skyfall(){
        // Wide recoil braces at the feet and an armored pivot between them.
        for(float s:{-1.f,1.f}){
            for(float z:{-1.91f,1.91f}){
                plate(track,{s*1.95f,.13f,z},.91f,.83f,.24f,.21f);
                plate(team,{s*1.95f,.37f,z},.73f,.67f,.11f,.14f);
            }
            collar(ink,{s*1.05f-.27f,1.63f,0},.55f,.54f,1,Across);
            collar(steel,{s*1.32f-.055f,1.63f,0},.43f,.11f,1,Across);
            collar(plasma,{s*1.39f-.03f,1.63f,0},.27f,.06f,1,Across);
            plate(hull,{s*.73f,1.01f,.06f},.58f,1.16f,1.19f,.19f,.83f);
            plate(team,{s*.73f,2.2f,.06f},.52f,1.03f,.14f,.14f);
        }
        // Build along -Z, then pitch the entire sleeve and all normals onto
        // the existing elevated bore. The twin runners extend past the muzzle.
        auto barrel=vertices.size();
        collar(ink,{0,0,-5.03f},.36f,5.35f,1.23f,Aft);
        for(float s:{-1.f,1.f}){
            plate(steel,{s*.41f,-.21f,-2.91f},.24f,5.06f,.42f,.075f);
            plate(plasma,{s*.41f,.21f,-2.91f},.13f,4.73f,.045f);
            plate(team,{s*.41f,-.26f,-5.21f},.34f,.72f,.59f);
        }
        for(int j=0;j<4;++j){
            float z=-1.08f-j*.88f;
            collar(alloy,{0,0,z},.47f,.33f,1,Aft);
            collar(plasma,{0,0,z-.07f},.451f,.07f,1,Aft);
        }
        collar(team,{0,0,-4.84f},.54f,.68f,1,Aft);
        collar(hull,{0,0,-5.04f},.56f,.21f,1,Aft);
        collar(ink,{0,0,-5.07f},.44f,.06f,1,Aft);
        collar(plasma,{0,0,-5.09f},.32f,.03f,1,Aft);
        collar(ink,{0,0,-5.12f},.24f,.04f,1,Aft);
        auto pitch=[](float& y,float& z){
            constexpr float c=.991445f,s=.130526f;
            float h=y*c-z*s;
            z=y*s+z*c;
            y=h;
        };
        for(auto i=barrel;i<vertices.size();++i){
            auto& v=vertices[i];
            pitch(v.y,v.z);
            pitch(v.ny,v.nz);
            v.y+=1.82f;
        }
    }
};
}
