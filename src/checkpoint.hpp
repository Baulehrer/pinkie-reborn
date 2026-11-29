#pragma once
#include "vehicle.hpp"
namespace pinkie {
// Original 0x81434..0x8143f; saved coordinates are words, not full fixed point.
struct Checkpoint {
    bool captured=false;
    int16_t x=0,y=0,level=0;
    uint32_t handler=0;
    void capture(const Player& player,const Vehicle& vehicle,int16_t current_level);
    void board(){captured=false;x=y=0;}
    bool restore(Vehicle& vehicle,int16_t current_level) const;
};
bool consume_life(int& lives);
}
