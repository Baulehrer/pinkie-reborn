#pragma once
#include "portal.hpp"
namespace pinkie {
// Shop-specific vehicle script 0x6cf3e..0x6cfc6 and existing portal exit.
struct ShopExitSequence {
    Vehicle vehicle;
    PortalSequence portal;
    uint32_t handler=0;
    uint8_t counter=0;
    uint16_t timeout=0;
    uint32_t portal_tick=0;
    int view_x=493;
    void reset();
    void begin(Player& player);
    bool step(Player& player,uint16_t control);
};
}
