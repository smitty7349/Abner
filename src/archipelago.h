#pragma once
#include "world.h"

namespace riven::archipelago {
// Work in a 192-square chart. Coordinates measure distance from the central
// island. The home harbors and the main island chain are mirrored.
struct Chart {
    V island;              // far island claimed by each quadrant
    V radius;
    float western,northern; // offshore rocks flanking the central island
};
inline const Chart& chart(MapId id){
    static constexpr Chart routes[]={
        {{29,23},{10,7},46,33}, // Rust Badlands
        {{21,29},{7,10},38,49}, // Verdant Delta
        {{26,26},{8,8},48,48},  // Compass Lake
        {{31,28},{7,10},36,37}, // Ember Rifts
        {{26,22},{9,7},49,41},  // Orchid Basin
        {{24,32},{10,6},32,42}, // White Narrows
        {{25,25},{8,9},44,34},  // Mirror Salt
        {{31,23},{10,6},47,34}, // Crown Marsh
        {{20,27},{7,9},32,43},  // Whale Sound
        {{25,28},{11,7},41,39}, // Crescent Shelf
        {{32,23},{7,8},49,32},  // Foundry Locks
        {{28,28},{9,9},39,39}   // Starfall
    };
    static_assert(std::size(routes)==2+mapCount-int(MapId::Compass));
    return routes[id<MapId::Serpent?int(id)-int(MapId::Badlands):int(id)-int(MapId::Compass)+2];
}
inline V southwest(const Landscape& map,V q){
    return map.middle+V{-q.x,q.z}*map.scale;
}
inline V inlet(const Navigation& map,int seat,Kind facility){
    // Keep the entire shipyard on navigable water even where the
    // shoreline doubles back. Its foundation snaps to even X, odd Z.
    bool yard=facility==Yard;
    V p=map.local(yard?V{36,95}:V{47,96},seat);
    V size=footprint(facility);
    auto open=[&](){
        if(map.coast(p)>-6)return false;
        for(int z=-int(size.z);z<size.z;++z)for(int x=-int(size.x);x<size.x;++x)
            if(!map.ok(map.cell(p)+z*map.W+x,Sea))return false;
        return true;
    };
    float step=p.z>map.middle.z?-1.f:1.f;
    while(fabsf(p.z-map.middle.z)>1&&!open())p.z+=step*(yard?2:1);
    return p;
}
inline void oreBelts(const Landscape& map,int seat,bool eight,vector<V>& seams){
    // With the three starter seams this puts ten within an engineer's
    // opening patrol and five in the outer district of each headquarters.
    bool inner=seat>=4;
    for(V offset:{V{-41,26},V{19,44},V{45,-30},V{-32,-33},V{-72,-18},
                  inner?V{-44,78}:V{-17,84},V{69,56},V{-120,56},V{13,138},
                  V{-83,-109},V{inner?104.f:141.f,29},V{110,-93}})
        seams.push_back(map.mirror(map.home(0)+offset,seat));
    // In an eight-seat game split the contested seams in each quadrant
    // between its two seats. The three middle sites give way to inner bases.
    V sites[]={{87,43},{71,29},{82,9},{66,7},{47,15},{54,35},{32,53},
               {27,86},{10,69},{8,57},{13,21},{3,3},chart(map.id).island};
    constexpr int quadrant[]={0,1,2,3,0,3,2,1};
    int first=inner?8:0;
    int count=eight?5:int(std::size(sites));
    for(int j=first;j<first+count;++j)
        seams.push_back(map.mirror(southwest(map,sites[j]),quadrant[seat]));
}
}
