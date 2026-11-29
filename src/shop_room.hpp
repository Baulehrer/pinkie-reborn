#pragma once
#include "shop.hpp"
#include "shop_actors.hpp"
#include "shop_exit.hpp"
#include "shop_entry.hpp"
namespace pinkie {
// Ready phase and scripted departure of the original shop loop.
struct ShopRoomState {
    Assets physics;
    Level level;
    Player actor;
    bool ready=false,scripted_exit=false,entry_started=false;
    ShopActors effects;
    ShopExitSequence exit;
    ShopEntrySequence entry;
    void begin_entry();
    bool start(const Assets& assets,const Player& account,const std::array<bool,9>& sold);
    void stock(const Player& account,const std::array<bool,9>& sold);
    // True when leaving: boarding boundary for narrow fixtures, otherwise after the portal countdown.
    bool step(Player& account,std::array<bool,9>& sold,const InputState& input);
};
}
