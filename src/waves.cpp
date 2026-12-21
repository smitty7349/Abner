#include "game.h"

namespace riven {
bool Game::stageUnit(const Entity& producer,Entity& child){
    // Called just before popping the front job. Advance every later wave
    // on this line too. A repeat appended at the back has no reservation.
    for(auto& wave:waves)for(auto& slot:wave.slots){
        if(slot.producer!=producer.id||slot.member)continue;
        if(slot.index>0){--slot.index;continue;}
        slot.member=child.id;
        // Loaded transports wait at the producer until dispatch.
        if(!child.loading)command(child,wave.stage);
        child.wave=wave.id;
        ++wave.ready;
    }
    return child.wave!=0;
}

void Game::updateWaves(){
    for(auto& wave:waves){
        // Resolve by id because units and factories can disappear independently.
        // A completed member no longer depends on its original producer.
        auto lost=[&](const Wave::Slot& slot){
            if(slot.member){
                auto* unit=get(slot.member);
                return !unit||unit->wave!=wave.id;
            }
            auto* site=get(slot.producer);
            return !site||slot.index>=int(site->queue.size());
        };
        auto& slots=wave.slots;
        slots.erase(std::remove_if(slots.begin(),slots.end(),lost),slots.end());
        wave.total=int(slots.size());
        wave.ready=int(std::count_if(slots.begin(),slots.end(),[](auto& slot){return slot.member!=0;}));
        if(!wave.total||wave.ready<wave.total)continue;

        dispatched=wave.id;
        sent=0;
        for(auto& slot:slots){
            auto& unit=*get(slot.member);
            unit.wave=0;
            if(unit.loading){
                if(deliver(unit,wave.order.p,wave.order.beacon).empty())++sent;
            }else if(command(unit,wave.order.p,false,0,false,wave.order.beacon))++sent;
        }
    }
    waves.erase(std::remove_if(waves.begin(),waves.end(),[](const Wave& wave){
        return wave.ready==wave.total;
    }),waves.end());
}
}
