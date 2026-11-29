#pragma once
#include "assets.hpp"
#include "camera.hpp"
namespace pinkie {
struct Player;
// Boss callers 0x69416, 0x6a004, 0x6b03c and 0x6b6b0.
void enforce_boss_damage(Player& player);
void finish_boss_player_tick(Player& player,unsigned section);
struct BossMotion {
    int16_t visual_x=0,visual_y=0,offset_x=0,offset_y=0,vx=0,vy=0;
    uint32_t phase=0,next_phase=0;
    uint16_t delay=0;
};
BossMotion boss_motion(const BossArena& arena);
// Original 0x6c172 position stage; encounter-specific phase dispatch follows it.
void advance_boss_offsets(BossMotion& state);
// Original 0x6c230 shared phase delay. Returns whether it handled this phase.
bool step_boss_wait(BossMotion& state);
Camera boss_actor_camera(int player_x);
int boss_vertical_camera(int player_y);
}
