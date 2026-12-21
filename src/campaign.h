#pragma once
#include "rules.h"
#include <iosfwd>

namespace riven {
struct Game;

enum class Feat {Mines,Air,Hold,Upgrade,Ports,Sweep,Airlift,Screen,Supply,Coalition,Escort,Raid,Beachhead};
struct Operation {
    const char *name,*story,*goal,*bonus,*hint;
    MapId map;
    MatchMode mode;
    MatchRules rules;
    int sides,cacheTarget;
    Feat feat;
    bool teams=false;
};
inline constexpr int teamCampaign=10,operationCount=13,campaignStars=operationCount*3;
inline string operationNumber(int index){return (index<9?"0":"")+std::to_string(index+1);}
inline constexpr std::array<Operation,operationCount> operations={{
    {"First Light","The coastal grid went dark at dawn. Reconnect the signal chain before the rival fleet closes the Sound.",
     "Drain their 450 points or lead at 12:00.","Run three extractors together","Send hover-raiders to the nearest beacon, then the island.",
     MapId::Sound,MatchMode::Classic,{12,450,12,840,110},2,1,Feat::Mines},
    {"The Courier","A courier vanished in the reeds. Bring the missing charts home through the winding river.",
     "Return three flags or lead at 12:00.","Finish an airfield","Send a hover-raider to their flag. Keep your flag at home to score.",
     MapId::Serpent,MatchMode::Flags,{12,3,0,970,125},2,1,Feat::Air},
    {"Copper Crown","The charts point to an old transmitter in the salt pools. It only works while you control the island.",
     "Hold C for 240 seconds or lead at 14:00.","Score on three beacons at once","Hover units cross water. Tanks need a dropship to reach C.",
     MapId::Copper,MatchMode::Hill,{14,240,0,950,100},2,2,Feat::Hold},
    {"Lockkeeper","Three crews reach the gates at once. Reopen the industrial locks and power the route north.",
     "Have the most outpost points at 16:00.","Reach HQ tier 3","Spread out early. Keep scoring over time and build a Tech Core.",
     MapId::Foundry,MatchMode::Frontier,{16,0,0,1250,95,10},3,2,Feat::Upgrade},
    {"White Silence","A blockade is cutting the northern islands off from the coast. Keep your command link alive through the ice.",
     "Break their HQ after 08:00 or lead on HP at 15:00.","Run all three factory types together","Repair your HQ before time runs out. Equal health is a draw.",
     MapId::Icebreaker,MatchMode::Siege,{15,0,8,1150,110},2,2,Feat::Ports},
    {"Breakwater","Every remaining crew has converged on Starfall. Link the eight channels and bring the network back online.",
     "Lead on total outpost points at 20:00.","Score on six outposts at once","Keep inland roads connected. Hover units can claim the island.",
     MapId::Starfall,MatchMode::Frontier,{20,0,0,1350,90,20},4,3,Feat::Sweep},
    {"Crater Crossing","The restored network picks up a distress call from a crater island. The runway is flooded. Move armor by air.",
     "Lead on total time holding C at 22:00.","Land 4 passengers and score on C with a tank",
     "At an airfield press U, R, Enter. Send fighters ahead. Right-click C to land.",
     MapId::Luna,MatchMode::Hill,{22,0,0,1400,100},2,3,Feat::Airlift},
    {"Glass Curtain","The island crew traced the attack to the ice channels. Secure the harbor while your fleet flanks their HQ.",
     "Break their HQ after 16:00 or lead on HQ health at 24:00.","Shield your HQ and a flak battery together",
     "Build a base shield between HQ and flak. Use the sheltered channels for a naval approach.",
     MapId::Glass,MatchMode::Siege,{24,0,16,1500,95},2,3,Feat::Screen},
    {"Sky Bridge","Ice shelves separate three stranded crews. A solar station can move supplies across the narrows faster than ships.",
     "Lead on total outpost points at 26:00.","Complete 2 orbital deliveries and score on 4 posts",
     "Build a Tech Core. Press Ctrl+O then 1. Choose a held post and press 3 or 4 for a delivery.",
     MapId::White,MatchMode::Frontier,{26,0,0,1550,90,10},3,4,Feat::Supply},
    {"Crown of Tides","The final signal comes from a flooded lowland. Hold the roads, control the tidal creeks and protect your skies.",
     "Lead on total outpost points at 30:00.","Score on 7 posts with a tank, cruiser and jet deployed",
     "Use an AA cruiser on the water and an interceptor above the tanks. Creeks split land routes.",
     MapId::Crown,MatchMode::Frontier,{30,0,0,1750,85,20},4,5,Feat::Coalition},
    {"The Broken Crossing","Guard the coast while your ally lands at E. At 08:00 a repair convoy sets out. A storm follows its arrival.",
     "Lead on team outpost points at 22:00.","Escort a convoy to earn a loaded carrier in mission 12",
     "Ctrl+F, 1, A guards home. At 08:00 try Ctrl+F, 8 to escort. Keep guns near the convoy.",
     MapId::Whale,MatchMode::Frontier,{22,0,0,1250,110,10},2,2,Feat::Escort,true},
    {"Break the Blockade","The enemy convoy carries repair kits to F. Cut it off before it reaches the central island.",
     "Lead on team outpost points at 22:00.","Raid a convoy to bring two gunships into mission 13",
     "Press Insert to find the convoy. Outnumber its guards. Ctrl+F, 3, F sends a raid to the beach.",
     MapId::Crescent,MatchMode::Frontier,{22,0,0,1400,105,10},2,3,Feat::Raid,true},
    {"Storm's End","Their Skyfall has range. Your Bastion has a shield. Move a landing force before the storm blinds your radars.",
     "Lead on team outpost points at 26:00.","Land 4 troops and score at E and F with an experimental",
     "Send the loaded carrier to E. Shift focus to F as the storm cuts radar. Keep a scout forward.",
     MapId::Compass,MatchMode::Frontier,{26,0,0,1650,100,20},2,4,Feat::Beachhead,true}
}};

// The reward goes to the scoring owner on the exact simulation tick.
// Unclaimed cargo moves on, adding up to two crates to the next payout.
struct Voyage {
    static constexpr int interval=100*20;
    int index=-1,caches=0,value=180,lastOwner=-1,lastValue=0;
    bool achieved=false;
    bool active()const{return index>=0;}
    const Operation& mission()const{return operations[index];}
    int awards()const{return 1|(achieved?2:0)|(caches>=mission().cacheTarget?4:0);}
    void start(Game& g,int id,bool reinforcement=false);
    void step(Game& g);
};
struct Logbook {
    std::array<int,operations.size()> awards{},bestLevel{};
    int wins=0,played=0;
    int stars()const{
        int total=0;
        for(int mask:awards)for(int bit:{1,2,4})if(mask&bit)++total;
        return total;
    }
    int next()const{
        // A fresh profile may start with the team campaign. Keep offering
        // its next briefing until the three-operation tour is complete.
        if(awards[teamCampaign])
            for(int i=teamCampaign+1;i<operationCount;++i)if(!awards[i])return i;
        for(int i=0;i<int(awards.size());++i)if(!awards[i])return i;
        return int(awards.size());
    }
    bool open(int id)const{
        return id>=0&&id<int(awards.size())&&(id==0||id==teamCampaign||awards[id-1]);
    }
    bool reinforcement(int id)const{
        return id>teamCampaign&&id<operationCount&&(awards[id-1]&2);
    }
    void finish(const Game& g);
};
struct Preferences {
    int music=40,effects=80,pan=100;
    bool edge=false,reduced=false,fullscreen=false,muted=false,assist=true;
    std::array<Logbook,3> books{};
    bool read(std::istream& input);
    void write(std::ostream& output)const;
    bool load();
    bool save();
private:
    std::string lastSaved;
};
}
