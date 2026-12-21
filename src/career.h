#pragma once
#include "rules.h"
#include "climate.h"

namespace riven {
struct Game;
struct Entity;
enum Pathway {Industry,Fortification,Aerospace,Maritime,Logistics};
inline constexpr int careerSkillLimit=10;
struct Faction {
    const char *name,*leader,*title,*works,*benefit;
    Kind unit,facility;
    int specialty,branches[2];
};
inline constexpr Faction factions[]={
    {"Independent","Free command","","","",Raider,Factory,-1,{-1,-1}},
    {"Iron Dominion","Marshal Sera Voss","Anvil","Forge","Factory network earns +1 metal/s",Tank,Factory,Industry,{Fortification,Logistics}},
    {"Tideborn","Admiral Niko Sen","Skimmer","Tide dock","Shipyards refine 1 crystal per 20s",Boat,Yard,Maritime,{Industry,Aerospace}},
    {"Aether Union","Captain Aya Vol","Zephyr","Skyport","Airfields repair aircraft by 3 HP/s",Jet,Field,Aerospace,{Maritime,Logistics}},
    {"Eclipse","Director Ivo Lux","Wisp","Veil","Jammers restore raiders by 4 HP/s",Raider,Jammer,Logistics,{Aerospace,Industry}},
    {"Verdant Collective","Warden Tali Moss","Keeper","Nursery","Depots grow 1 biomass per 20s",Engineer,Depot,Fortification,{Logistics,Maritime}}
};
inline constexpr int factionCount=int(std::size(factions))-1;
// Plain counters travel with the simulation when a battle is suspended.
// Career bonuses apply only to elective career matches and world conquest.
struct CareerMatch {
    bool enabled=false,weather=false;
    // The legacy weather flag still selects rain, snow and fog in sequence.
    int fixedSky=0,lightMode=0;
    int faction=0,path=0,planet=0;
    int province=-1,rival=0,paint=0,skin=0,elite=-1;
    int rank=1;
    std::array<int,5> skills{};
    int captured=0,islands=0,built=0,mines=0,trained=0,naval=0,losses=0,defeated=0;
    int deficit=0,peak=0,recalls=0;
    float income=0;
    std::array<int,MeshCount> made{};
    void setClimate(int skyPreset,int lightPreset){
        weather=skyPreset==cycling;
        fixedSky=skyPreset>=0&&skyPreset<cycling?skyPreset:0;
        lightMode=clamp(lightPreset,0,cycling);
    }
    int weatherMode()const{return weather?cycling:fixedSky;}
    int sky(int ticks,int seed)const{return weather?weatherAt(ticks,seed):fixedSky;}
    ClimateFrame climate(int ticks,int seed)const{return climateAt(ticks,seed,weatherMode(),lightMode);}
    float sunAltitude(float seconds)const{
        constexpr float fixed[]={1.f,.08f,-1.f,.08f};
        return lightMode==cycling?cosf(seconds*(2*pi/solarSeconds)):fixed[lightMode];
    }
    float tech(int side,int branch)const{
        if(!enabled||side)return 0;
        const auto& f=factions[faction];
        // Preserve the first three ranks and the full leader bonuses. Only
        // invested points count toward the fifth and tenth rank perks.
        int n=skills[branch];
        float strength=min(n,3)+.25f*max(0,n-3);
        return strength+(branch==f.specialty)+(path&&branch==f.branches[path-1]);
    }
    const char* signature(int side,Kind k)const{
        if(!enabled||side||!faction)return nullptr;
        const auto& f=factions[faction];
        return k==f.unit?f.title:k==f.facility?f.works:nullptr;
    }
    void update(Game& game);
    void secured(Game& game,int id);
};
int veteran(const Entity& unit);
}
