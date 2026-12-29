#pragma once
#include "world.h"

namespace riven {
struct Game;

enum class Strategy {Industrialist,Aggressor,Admiral,AirMarshal,Fortress,Saboteur,Opportunist,Strategist};
struct Doctrine {
    const char* name;
    const char* summary;
    Kind investment,unit;
};
inline constexpr Doctrine doctrines[]={
    {"Industrialist","Adds extractors and tanks. Guards the approaches to home.",Mine,Tank},
    {"Aggressor","Builds a forward depot and sends raiders into enemy territory.",Depot,Raider},
    {"Admiral","Opens a naval yard early. Cruisers cover island crossings.",Yard,Cruiser},
    {"Air Marshal","Builds an airfield and sends gunships to contested positions.",Field,Gunship},
    {"Fortress","Fortifies the base and reinforces threatened holdings.",ShieldHub,ShieldPack},
    {"Saboteur","Screens the base with a jammer. Moles raid identified infrastructure.",Jammer,Mole},
    {"Opportunist","Adds radar and fast scouts to seize lightly held posts.",Radar,Raider},
    {"Strategist","Invests in heavy weapons and concentrates force at close contests.",Core,Arty}
};
Strategy commanderStrategy(const Game& g,int side,int wing=0);

enum class Parley {Ceasefire,Gift,Reinforce,Joint};
struct Pact {
    static constexpr int duration=90*ticksPerSecond,cooldown=180*ticksPerSecond,gift=100;
    int side=0,until=0;
    int objective=-1; // A public outpost or -1 for home reinforcement.
    std::array<int,4> squad{};
    bool active(int tick)const{return tick<until;}
    bool sent()const{return squad[0]!=0;}
    bool assigned(int id,int tick)const{
        return active(tick)&&sent()&&std::find(squad.begin(),squad.end(),id)!=squad.end();
    }
};
string negotiate(Game& g,int side,Parley proposal,int beacon=-1,const vector<int>& selected={});
void updatePact(Game& g);

enum DiplomacyAction {
    DiplomacyOpen=7300,DiplomacyClose,DiplomacyAllies,PrevPost,NextPost,
    DiplomacyProposal=7310,DiplomacySide=7320,DiplomacyEnd=7330
};
struct DiplomacyPanel {
    bool open=false;
    int side=1,post=0;
    string feedback;
};
}
