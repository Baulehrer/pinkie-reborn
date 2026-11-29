#pragma once
#include "player.hpp"
#include "original_random.hpp"

namespace pinkie {
// Original type-2 state, independent of the generic actor's integer coordinates.
struct Vehicle;
struct Egg {
    int16_t animation_delay=0, recovery_delay=0;
    uint8_t jump_phase=0;
    uint32_t jump_script=0;
    int shell_events=0, shell_x=0, shell_y=0;
    uint16_t slot_mask = 0;
    int32_t x = 0, y = 0, vx = 0, vy = 0;
    uint32_t flags = 0, frame = 0x6fbe6, handler = 0x7558c;
    int32_t slope_vx = 0, slope_vy = 0;
    int probe_col = 0, probe_row = 0; // A2 tile cursor preserved by slope helper
    int16_t air_ticks = 0, cooldown = 0, crack_impulse = 0;
};
void step_egg(Egg& egg, Player& player, const Assets& assets, Level& level, bool& fire_edge, uint32_t tick, Vehicle* vehicle = nullptr, OriginalRandom* random = nullptr);
struct ShellFragment { int32_t x=0,y=0,vx=0,vy=0;bool active=true; };
void step_shell_fragment(ShellFragment& fragment,bool visible);
void release_egg(Egg& egg, Player& player);

}
