#pragma once
#include "shop_exit.hpp"
namespace pinkie {
// Original shop entry: portal pass, 60/43/25 vehicle script, ten player visits.
struct ShopEntrySequence {
    bool active=false;
    uint32_t player_handler=0x6e2ea;
    uint8_t counter=0,walk_counter=0;
    void begin(Player& player,ShopExitSequence& scene);
    void step(Player& player,ShopExitSequence& scene,const Assets& assets,Level& level,const InputState& input);
};
}
