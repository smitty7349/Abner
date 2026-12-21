#pragma once
#include <string>

namespace riven {
struct Game;

// One local, unfinished single-player match per profile. The caller owns the
// opaque session bytes (camera, selection, etc.) and validates them separately.
bool saveCheckpoint(const Game& game,int slot,const std::string& extra);
bool loadCheckpoint(Game& game,int slot,std::string& extra);
bool hasCheckpoint(int slot);
void clearCheckpoint(int slot);
}
