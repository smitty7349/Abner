#pragma once
#include "world.h"

namespace riven {
inline constexpr int cycling=4,solarSeconds=420;
inline constexpr const char* skyPresetNames[]={"Clear","Fog","Rain","Snow","Cycle"};
inline constexpr const char* lightPresetNames[]={"Day","Sunset","Night","Sunrise","Cycle"};
inline constexpr const char* skyEffects[]={
    "Normal movement and radar range.",
    "Sight -20%. Use ridges or radar. Reeds and trees hide troops.",
    "Flight speed -12%. Radar range -10%. Sonar works normally.",
    "Land speed -15% outside rock cover. Hover units keep their speed.",
    "75s clear, then 45s of fog, rain or snow."
};
inline constexpr const char* lightEffects[]={
    "Normal visual range.",
    "Sight -10%. Radar and recon retain their reach.",
    "Sight -25%. Use scouts, radar and recon.",
    "Sight +10%. Spot enemy formations earlier.",
    "7 minutes from noon to noon. Light changes sight on both sides."
};
inline constexpr float lightSight[]={1.f,.9f,.75f,1.1f};

struct ClimateFrame {
    int sky,nextSky,skySeconds;
    int light,nextLight,lightSeconds;
};
// Day straddles noon. The changes in visibility follow the existing sun
// animation, with two one-minute windows around the horizon crossings.
inline ClimateFrame climateAt(int ticks,int seed,int weatherMode,int lightMode){
    ClimateFrame f{weatherMode,weatherMode,0,lightMode,lightMode,0};
    const int seconds=ticks/ticksPerSecond;
    if(weatherMode==cycling){
        f.sky=weatherAt(ticks,seed);
        const int second=seconds%weatherCycle;
        f.skySeconds=(f.sky?weatherCycle:clearSeconds)-second;
        f.nextSky=f.sky?0:1+(seed+seconds/weatherCycle)%3;
    }
    if(lightMode==cycling){
        const int second=seconds%solarSeconds;
        f.light=second<75||second>=345?0:second<135?1:second<285?2:3;
        f.nextLight=(f.light+1)%4;
        constexpr int ends[]={75,135,285,345};
        f.lightSeconds=ends[f.light]-second+(second>=345?solarSeconds:0);
    }
    return f;
}
}
