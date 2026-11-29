#pragma once
#include "contacts.hpp"
namespace pinkie {
struct Roamer {
    int32_t x=0,y=0,vx=0,vy=0,slope_vx=0,slope_vy=0;
    uint32_t flags=0,frame=0x701ea,handler=0x7a842;
    int16_t index=0,delay=0,idle=0;
    uint8_t facing_delay=0,phase=0;
};
Roamer spawn_roamer(const ObjectRecord& record,OriginalRandom& random);
bool step_roamer(Roamer& actor,const Player& player,const Assets& assets,const Level& level,uint32_t tick,uint16_t scene_gate=0);
}
