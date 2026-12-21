#pragma once
#include "game.h"

namespace riven {
constexpr int crewWait=20*ticksPerSecond;
constexpr int allExtractors=-1;
string assignCrew(Game& game,const vector<int>& selected,Kind work,int quantity,bool append,int sites=0,int nearest=0);
void updateCrew(Game& game);
float repairRate(const Game& game,const Entity& engineer);
int crewBonus(const Game& game,const Entity& engineer);
}
