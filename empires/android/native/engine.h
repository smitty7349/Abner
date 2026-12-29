#pragma once
#include "../../world.h"

namespace mobile {
// Call through one serialized worker. Nothing on the rendering thread reads
// the live simulation. A state snapshot contains the human player's view.
class Engine {
    empire::World world;
    bool ready=false;
public:
    std::string request(const std::string& op,int a,int b,int c,int d,int e,const std::string& file);
    std::string viewFor(int seat) const;
    // Defined only by the browser host. Seats are assigned by the room server.
    std::string roomCommand(int seat,const std::string& op,int a,int b,int c,int d,int e);
#ifdef __wasi__
    // Only the trusted server may access these private campaign checkpoints.
    uint32_t saveRoom();
    bool restoreRoom(uint32_t size);
#endif
};
}
