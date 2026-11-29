// Native player physics and water/current/damage dispatch.
//
// All positions/velocities are 16.16 fixed point in int32, exactly like the
// original: x/y are longs, velocities are longs added with add.l.
#pragma once

#include <cstdint>

#include "assets.hpp"

namespace pinkie {
struct Vehicle;

constexpr int32_t kOne = 0x10000;        // 1.0 in 16.16
constexpr int32_t kGravity = 0x10000;    // H2:0xc75a D0
constexpr int32_t kTerminal = 10;        // H2:0xc75a D1w (whole pixels)
constexpr int32_t kStrongGravity = 0x2000;
constexpr int32_t kStrongTerminal = 4;
constexpr int32_t kImpulseInit = -10;    // H2:0xd312
constexpr int32_t kImpulseDamage = -12;  // H2:0xcae2
constexpr int32_t kImpulseBounce = -8;   // H2:0xcfde
constexpr int kInvulnerableFrames = 150; // H2:0xcc10

struct InputState {
    bool left = false;
    bool right = false;
    bool jump = false;
    bool fire = false;
    bool confirm = false;
    bool restart = false;
    bool pause = false;
    bool down = false;
    bool map_toggle = false;
    bool shop = false;
    bool give_up = false;
};

enum class PlayerMode { Transported, Launched, Captured, Normal, Current, CurrentExit, WaterHazard, Damage, RecoverFall, RecoverGetUp, RecoverJump, Portal, Vehicle };
const char* player_mode_name(PlayerMode mode);
uint32_t player_handler(PlayerMode mode);

struct Player {
    int32_t x = 493 << 16;   // PLAYER_START_INIT 0x6ced8
    int32_t y = 32 << 16;
    int32_t vx = 0;
    int32_t vy = 0;
    bool fire_held = false, fire_edge = false, down_held = false;
    uint16_t joystick = 0x80, direction_edges = 0;
    bool grounded = false;
    bool facing_left = false;
    uint32_t flags = 0;
    int jump_ticks = 0;
    int forced_jump_ticks = 0;
    int body_height = 31;
    int air_ticks = 0;
    bool floor_effect=false;
    int floor_effect_x=0,floor_effect_y=0;
    bool bonus_effect=false;
    int bonus_effect_x=0,bonus_effect_y=0;
    uint16_t bonus_count=0;
    int32_t slope_vx = 0, slope_vy = 0;
    PlayerMode mode = PlayerMode::Normal;
    bool portal_camera=false;
    int portal_view_x=0,portal_view_y=0;
    uint16_t upgrades=0;
    int section=0;
    uint32_t physics_tick = 0;
    int water_air = 480;
    int32_t swim_phase = 0;
    int death_timer = 0;
    uint16_t sound_event = 0;
    int invulnerable = 0;
    uint32_t frame_address = 0x6ef70;
    int walk_index = 0;
    int walk_timer = 0;
    int skid_ticks = 0;
    int16_t idle_ticks = 0, idle_index = 0;
    uint32_t money = 0;
    uint32_t score = 0;
    int lives = 4;           // 0x7bb00, clamped to 4 (0x7bc2e)

    void spawn(int px, int py);
};

// One player update; frame-end counters are applied separately after actor updates.
// caller_d1 is an original ABI input to the no-direction swimming helper.
void step_player_vertical(Player& player,const Assets& assets,Level& level,const InputState& in,const Vehicle* vehicle=nullptr);
void step_player_horizontal(Player& player,const Assets& assets,Level& level,const InputState& in);
void step_player(Player& p, const Assets& assets, Level& level, const InputState& in, int16_t caller_d1 = 0,const Vehicle* vehicle=nullptr);

void request_player_crush(Player& player);
bool request_player_damage(Player& player, uint16_t damage_lock = 0);
// Contact mediator; direct drowning damage retains its separate fatal route.
bool request_player_hit(Player& player, uint16_t reaction_sound = 0x16e, bool force_recovery = false, uint16_t damage_lock = 0);
void finish_player_tick(Player& player);

// Ordinary on-foot visual branches from 0x72b24; special states remain open.
void select_player_frame(Player& player);

}  // namespace pinkie
