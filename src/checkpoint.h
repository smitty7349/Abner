#pragma once
#include <string>
#include <memory>

namespace riven {
struct Game;
std::string battleFrame(const Game& game);
bool restoreFrame(Game& game,const std::string& packed,std::shared_ptr<const Game>* baseline=nullptr);

// Banks 0..2 are manual. The other three hold a rolling recovery history.
inline constexpr int manualBanks=3,saveBanks=6;
// The caller owns the
// opaque session bytes (camera, selection, etc.) and validates them separately.
bool saveCheckpoint(const Game& game,int slot,const std::string& extra,int bank=0);
bool loadCheckpoint(Game& game,int slot,std::string& extra,int bank=0);
bool hasCheckpoint(int slot,int bank=0);
void clearCheckpoint(int slot,int bank=0);
}
