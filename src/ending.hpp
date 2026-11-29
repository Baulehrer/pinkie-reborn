#pragma once
#include "boss1.hpp"
namespace pinkie {
// Original ENDGAME room with scripted movement and live directional poses.
struct Ending:Boss1 {
    uint32_t vehicle_phase=0x6e2ea,player_phase=0x6e2ea;
    uint16_t counter=0;
    bool first_frame=true;
    void start(const Assets& assets,Player& player,OriginalRandom seed={});
    void step(const Assets& assets,Level& collision,Player& player,const InputState& input={});
};
}
