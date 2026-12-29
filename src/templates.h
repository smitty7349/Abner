#pragma once
#include "game.h"
#include <iosfwd>

namespace riven {
using Layout=vector<PlannedSite>;
using Recipe=std::array<int,10>;

Layout presetBase(int index);
Layout centerLayout(Layout sites);
Layout locateLayout(const Layout& layout,V target);
Layout buildingGrid(Kind kind,int count,V center,bool spaced);
// All known legal land and offshore deposits in distance order. Never expose hidden enemies.
Layout freeDeposits(const Game& game,const Entity& engineer,V center,int limit);
Layout autoSites(const Game& game,const Entity& engineer,Kind kind,int count,V center,bool spaced);
int fitNearby(const Game& game,const Entity& builder,Layout& sites);

int recipeIndex(Kind producerKind);
Recipe presetBatch(Kind producerKind);
int recipeTotal(const Recipe& recipe);
BatchResult queueRecipe(Game& game,const vector<int>& selected,const Recipe& recipe,
                        const Order* dispatch=nullptr,const Cargo& cargo={});

struct Templates {
    std::array<Layout,3> bases;
    std::array<Recipe,4> batches{};
    // Direct orders remember the last selection independently of the
    // passengers in a saved mix. Empty entries use the standard load.
    std::array<Cargo,4> loadouts{},batchCargo{};
    bool load();
    bool save() const;
    bool read(std::istream& in);
    void write(std::ostream& out) const;
};
}
