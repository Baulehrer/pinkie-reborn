#include "player.hpp"
#include "vehicle.hpp"
#include "movement.hpp"
#include "transport.hpp"

namespace pinkie {
namespace {
constexpr uint32_t kGround = 0x40000000, kSlope = 0x20000000, kJumpLatch = 2;
int word(int32_t value) { return static_cast<int16_t>(static_cast<uint32_t>(value) >> 16); }
void set_word(int32_t& value, int integer) {
    value = static_cast<int32_t>((static_cast<uint32_t>(integer) << 16) |
                                (static_cast<uint32_t>(value) & 0xffff));
}
int32_t add(int32_t a, int32_t b) {
    return static_cast<int32_t>(static_cast<uint32_t>(a) + static_cast<uint32_t>(b));
}
struct Tile { uint8_t kind = 0, flags = 0; int col = 0, row = 0; };
Tile tile(const Assets& assets, Level& level, int x, int y) {
    // Original collision buffer is MAP base minus four bytes: world x starts at 64.
    const int col = (static_cast<uint16_t>(x) >> 4) - kMapOriginX / 16;
    const int row = static_cast<uint16_t>(y) >> 4;
    if (col < 0 || row < 0 || col >= level.w || row >= level.h) {
        if(level.zero_collision_padding)return {assets.tile_class(0),assets.collision_flags(0),col,row};
        return {0, 0, col, row};
    }
    const auto id = level.ids[static_cast<size_t>(row) * level.w + col];
    return {assets.tile_class(id), assets.collision_flags(id), col, row};
}
bool ceiling(Player& p, const Assets& assets, Level& level) {
    const int x = word(p.x), y = word(p.y);
    const auto first = tile(assets, level, x + 7, y);
    const bool hit = y <= 8 || first.flags == 1 ||
        tile(assets, level, (first.col + 1 + kMapOriginX / 16) * 16, y).flags == 1 ||
        tile(assets, level, x + 24, y).flags == 1;
    if (hit) {
        const Tile probes[] = {first, tile(assets, level, (first.col + 1 + kMapOriginX / 16) * 16, y), tile(assets, level, x + 24, y)};
        for (const auto& probe : probes) {
            if (probe.flags != 1) continue;
            if (y > 8 && probe.kind == 102 && probe.col >= 0 && probe.row >= 0) {
                const size_t cell = static_cast<size_t>(probe.row) * level.w + probe.col;
                p.sound_event=0xde;
                for (const auto& block : level.breakables) if (block.cell == cell) {
                    level.ids[cell] = block.original;p.bonus_effect=true;
                    p.bonus_effect_x=(probe.col+4)*16;p.bonus_effect_y=probe.row*16;p.bonus_count=block.payload;break;
                }
            }
            break;
        }
        set_word(p.y, (y & ~15) + 16); p.vy = 0;
    }
    if (!hit && (p.flags & 4)) {
        const auto water = tile(assets, level, x + 16, y + 20);
        if (water.kind == 13) {
            set_word(p.vy, 1); p.water_air = 480;
            auto probe = [&](int col, int row) { return tile(assets, level, (col + 4) * 16, row * 16).flags; };
            if ((probe(water.col - 1, water.row) || probe(water.col + 1, water.row)) &&
                !probe(water.col - 1, water.row - 2) && !probe(water.col + 1, water.row - 2)) {
                set_word(p.vy, -12); p.flags &= ~4u; p.body_height = 31; p.sound_event = 0x120;
            }
        }
    }
    return hit;
}
void gravity(Player& p, int32_t increment, int terminal) {
    if (word(p.vy) != terminal) p.vy = add(p.vy, increment);
    else p.vy = terminal * kOne;
}
void slope(Player& p, const Assets& assets, Level& level) {
    p.slope_vx = p.slope_vy = 0;
    p.flags &= ~kSlope;
    if (p.vy < 0) return;
    const int x = word(p.x), y = word(p.y);
    for (int offset : {0, -16}) {
        const auto cell = tile(assets, level, x + 16, y + 34 + offset);
        const auto* profile = assets.slope(cell.kind);
        if (!profile) continue;
        const int height = profile->height[static_cast<uint16_t>(x) & 15];
        if (height == 255) continue;
        const int surface = cell.row * 16 + height;
        p.slope_vx = profile->vx; p.slope_vy = profile->vy;
        if (static_cast<uint16_t>(y + 35 - surface) < 18) {
            set_word(p.y, surface - 32);
            p.vy = kOne;
            p.flags |= kSlope | kGround;
        }
    }
}
void vertical(Player& p, const Assets& assets, Level& level, const InputState& in, bool swimming = false,const Vehicle* vehicle = nullptr) {
    p.floor_effect=false;p.bonus_effect=false;
    p.flags &= ~(kGround | kSlope);
    if (p.jump_ticks != 0) {
        set_word(p.y, word(p.y) - (p.forced_jump_ticks ? 12 : 8));
        if (!ceiling(p, assets, level)) {
            if (p.forced_jump_ticks) {
                set_word(p.vy, -10);
                if (--p.forced_jump_ticks != 0) return;
            } else {
                if (in.jump && ++p.jump_ticks != 12) return;
                p.vy = -6 * kOne;
            }
        }
        p.jump_ticks = p.forced_jump_ticks = 0;
        return;
    }
    gravity(p, swimming ? kStrongGravity : kGravity, swimming ? kStrongTerminal : kTerminal);
    p.y = add(p.y, p.vy);
    if (p.vy < 0) { ceiling(p, assets, level); return; }
    // Original 0x736ca..0x73706: fast descent into the vehicle bypasses terrain.
    const bool entering_vehicle=vehicle && word(p.vy)>4 &&
        static_cast<uint16_t>(word(p.y)+48-word(vehicle->y))<48 &&
        static_cast<uint16_t>(word(p.x)+8-word(vehicle->x))<16;
    if (!entering_vehicle) {
        slope(p, assets, level);
        if (!(p.flags & kSlope)) {
            const int x = word(p.x), y = word(p.y);
            const auto first = tile(assets, level, x + 7, y + p.body_height);
            const auto second = tile(assets, level, (first.col + 1 + kMapOriginX / 16) * 16, y + p.body_height);
            const auto third = tile(assets, level, x + 24, y + p.body_height);
            if (first.flags || second.flags || third.flags) {
                p.vy = kOne;
                set_word(p.y, (y & ~15) + (p.body_height == 23 ? 8 : 0));
                p.flags |= kGround;
                // Original 0x7377c..0x73844: brittle floor and falling block stacks.
                const auto ground=first.flags?first:second.flags?second:third;
                int col=ground.col,row=ground.row;
                auto id=[&](int c,int r)->uint8_t {return c>=0&&c<level.w&&r>=0&&r<level.h?level.ids[static_cast<size_t>(r)*level.w+c]:0;};
                auto write=[&](int c,int r,uint8_t value){if(c>=0&&c<level.w&&r>=0&&r<level.h)level.ids[static_cast<size_t>(r)*level.w+c]=value;};
                if(ground.kind==100){
                    if(!(id(col,row)&1))--col;
                    for(int dy=0;dy<2;++dy)for(int dx=0;dx<2;++dx)write(col+dx,row+dy,0);
                    set_word(p.vy,-16);p.sound_event=0x7e;
                    p.floor_effect=true;p.floor_effect_x=(col+4)*16;p.floor_effect_y=row*16;
                }else if(ground.kind==101 && p.air_ticks>8){
                    if(id(col,row)&1)--col;
                    int bottom=row;
                    while(bottom+1<level.h && assets.tile_class(id(col,bottom+1))==101)++bottom;
                    if(bottom-row!=1){
                        for(int r=bottom;r>row;--r)for(int dx=0;dx<2;++dx)write(col+dx,r,id(col+dx,r-1));
                        write(col,row,0);write(col+1,row,0);
                        set_word(p.vy,-8);p.sound_event=0x7e;
                    }
                }
            }
        }
    }
    const auto water = tile(assets, level, word(p.x) + 16, word(p.y) + 16);
    if (!(p.flags & 4) && water.kind == 13) {
        p.flags |= 4; p.jump_ticks = 0; set_word(p.vy, 2); p.vx = 0;
        p.body_height = 23; p.air_ticks = 0; p.water_air = 480;
        p.walk_index = p.walk_timer = 0; p.sound_event = 0x120;
    }
}
void horizontal(Player& p, const Assets& assets, Level& level, const InputState& in) {
    const auto params=movement_parameters(p.upgrades,p.section);
    if(p.section==4 && !(p.upgrades&32))p.vx=add(p.vx,p.slope_vx);
    int direction = 0;
    if (in.left) { p.swim_phase = 0; direction = -1; p.flags &= ~1u; }
    if (in.right) { p.swim_phase = 0; direction = 1; p.flags |= 1; }
    if (direction != 0) {
        p.vx = add(p.vx, direction * params.foot_accel);
        int32_t normalized = direction < 0 ? static_cast<int32_t>(0u - static_cast<uint32_t>(p.vx)) : p.vx;
        if (word(normalized) == 4 || word(normalized) == 5) normalized = 4 * kOne;
        p.vx = direction < 0 ? static_cast<int32_t>(0u - static_cast<uint32_t>(normalized)) : normalized;
    } else if (p.vx < 0) {
        const auto before = static_cast<uint32_t>(p.vx);
        p.vx = add(p.vx, params.foot_drag);
        if (static_cast<uint64_t>(before) + params.foot_drag > UINT32_MAX) p.vx = 0;
    } else if (p.vx > 0) p.vx = p.vx < params.foot_drag ? 0 : p.vx - params.foot_drag;
    p.x = add(p.x, p.vx);
    const int x = word(p.x), y = word(p.y);
    const int dx = p.vx < 0 ? 7 : 24;
    if (tile(assets, level, x + dx, y).flags == 1 ||
        (!(p.flags & kSlope) && tile(assets, level, x + dx, y + p.body_height).flags == 1)) {
        set_word(p.x, (x & ~15) + (p.vx < 0 ? 9 : 7)); p.vx = 0;
    }
    p.facing_left = !(p.flags & 1);
}
void sequence(Player& p, const uint32_t* frames, int count, int delay) {
    p.walk_index %= count;
    p.frame_address = frames[p.walk_index];
    if (p.walk_timer) --p.walk_timer;
    else { p.walk_timer = delay; p.walk_index = (p.walk_index + 1) % count; }
}
void friction(int32_t& velocity, uint32_t amount) {
    if (velocity < 0) {
        const uint32_t before = static_cast<uint32_t>(velocity);
        velocity = add(velocity, static_cast<int32_t>(amount));
        if (static_cast<uint64_t>(before) + amount > UINT32_MAX) velocity = 0;
    } else if (velocity > 0) velocity = static_cast<uint32_t>(velocity) < amount ? 0 : velocity - amount;
}
void current_frame(Player& p) {
    constexpr uint32_t forward[] = {0x6f29e,0x6f2b4,0x6f2ca,0x6f2e0,0x6f2f6,0x6f30c};
    constexpr uint32_t reverse[] = {0x6f30c,0x6f2f6,0x6f2e0,0x6f2ca,0x6f2b4,0x6f29e};
    sequence(p, p.vx < 0 || p.vy < 0 ? forward : reverse, 6, 1);
}
void update_normal(Player&, const Assets&, Level&, const InputState&, int16_t,const Vehicle*);
void current_exit(Player& p, const Assets& assets, Level& level, const InputState& in,const Vehicle* vehicle) {
    current_frame(p);
    if (p.vx == 0 && p.vy == 0) {
        p.mode = PlayerMode::Normal; p.walk_index = p.walk_timer = 0;
        const auto surface = tile(assets, level, word(p.x) + 16, word(p.y) + 16);
        if (surface.flags) set_word(p.y, (word(p.y) & ~15) - 8);
        update_normal(p, assets, level, in, surface.flags,vehicle);
        return;
    }
    friction(p.vx, 0x18000); p.x = add(p.x, p.vx);
    friction(p.vy, 0x18000); p.y = add(p.y, p.vy);
}
void current(Player& p, const Assets& assets, Level& level, const InputState& in,const Vehicle* vehicle) {
    if (((p.physics_tick - 1) & 7) == 0) p.sound_event = 0x126;
    current_frame(p);
    const auto cell = tile(assets, level, word(p.x) + 16, word(p.y) + 12);
    switch (cell.kind) {
        case 120: set_word(p.y, word(p.y) - 8); set_word(p.vy, -8); p.vx = 0;
                  set_word(p.x, cell.col * 16 + kMapOriginX - 8); break;
        case 121: set_word(p.y, word(p.y) + 8); set_word(p.vy, 8); p.vx = 0;
                  set_word(p.x, cell.col * 16 + kMapOriginX - 8); break;
        case 122: set_word(p.x, word(p.x) - 8); set_word(p.vx, -8); p.vy = 0;
                  set_word(p.y, cell.row * 16); break;
        case 123: set_word(p.x, word(p.x) + 8); set_word(p.vx, 8); p.vy = 0;
                  set_word(p.y, cell.row * 16); break;
        default: p.mode = PlayerMode::CurrentExit; current_exit(p, assets, level, in,vehicle); break;
    }
}
void update_normal(Player& p, const Assets& assets, Level& level, const InputState& in, int16_t caller_d1,const Vehicle* vehicle) {
    const bool water_at_entry = (p.flags & 4) != 0;
    if (water_at_entry) {
        if (p.water_air == 0) { request_player_damage(p); return; }
        if ((p.physics_tick - 1) & 1) --p.water_air;
        if (in.jump) { p.swim_phase = 0; if (p.flags & kGround) set_word(p.vy, -1); }
        if (in.down) { p.swim_phase = 0; if (p.flags & kGround) set_word(p.vy, -1); }
        // The original zero-acceleration path still consumes the inherited D1 terminal.
        gravity(p, in.down ? 0x4000 : in.jump ? -0x8000 : 0, in.down ? 4 : in.jump ? -4 : caller_d1);
        vertical(p, assets, level, in, true,vehicle);
        const auto cell = tile(assets, level, word(p.x) + 16, word(p.y) + 12);
        if (!in.down && cell.kind == 12 && word(p.vy) != -4) p.vy = add(p.vy, -0x8000);
        if (cell.kind >= 120 && cell.kind <= 123) {
            p.mode = PlayerMode::Current; p.walk_index = p.walk_timer = 0;
            set_word(p.x, cell.col * 16 + kMapOriginX - 8); set_word(p.y, cell.row * 16);
            current(p, assets, level, in,vehicle); return;
        }
        if (p.invulnerable == 0 && cell.kind == 14) {
            request_player_crush(p);
            return;
        }
    } else {
        vertical(p, assets, level, in,false,vehicle);
        if (p.flags & kGround) {
            if (!in.jump) p.flags &= ~kJumpLatch;
            else if (!(p.flags & kJumpLatch)) {
                p.jump_ticks = 1; p.flags &= ~(kGround | kSlope); p.flags |= kJumpLatch;
                set_word(p.vy, -8);p.sound_event=0xd8;
            }
        }
    }
    horizontal(p, assets, level, in);
    p.grounded = (p.flags & kGround) != 0;
    select_player_frame(p);
    if (!(p.flags & 4)) {
        if (!p.grounded && p.vy >= 0) ++p.air_ticks;
        else p.air_ticks = 0;
    }
}

}

void Player::spawn(int px, int py) {
    x = px * kOne; y = py * kOne; vx = vy = 0;
    fire_held = fire_edge = down_held = false; joystick=0x80;direction_edges=0;
    grounded = false; invulnerable = 0; flags = 0;
    jump_ticks = forced_jump_ticks = air_ticks = 0; body_height = 31;
    floor_effect=false;floor_effect_x=floor_effect_y=0;
    bonus_effect=false;bonus_effect_x=bonus_effect_y=0;bonus_count=0;
    slope_vx = slope_vy = 0;
    portal_camera=false;portal_view_x=portal_view_y=0;
    mode = PlayerMode::Normal; physics_tick = 0; water_air = 480; swim_phase = 0; death_timer = 0; sound_event = 0;
    frame_address = facing_left ? 0x6ef5a : 0x6ef70;
    walk_index = walk_timer = skid_ticks = 0;
    idle_ticks = idle_index = 0;
}
const char* player_mode_name(PlayerMode mode) {
    switch (mode) {
        case PlayerMode::Transported: return "transported";
        case PlayerMode::Launched: return "launched";
        case PlayerMode::Captured: return "captured";
        case PlayerMode::Normal: return "normal";
        case PlayerMode::Current: return "current";
        case PlayerMode::CurrentExit: return "current_exit";
        case PlayerMode::WaterHazard: return "water_hazard";
        case PlayerMode::Damage: return "damage";
        case PlayerMode::Vehicle: return "vehicle";
        case PlayerMode::Portal: return "portal";
        case PlayerMode::RecoverFall: return "recover_fall";
        case PlayerMode::RecoverGetUp: return "recover_get_up";
        case PlayerMode::RecoverJump: return "recover_jump";
    }
    return "unknown";
}
uint32_t player_handler(PlayerMode mode) {
    switch (mode) {
        case PlayerMode::Transported: return 0x7a226;
        case PlayerMode::Launched: return 0x73aa2;
        case PlayerMode::Captured: return 0x7a05e;
        case PlayerMode::Normal: return 0x72fa6;
        case PlayerMode::Current: return 0x73126;
        case PlayerMode::CurrentExit: return 0x73226;
        case PlayerMode::WaterHazard: return 0x73524;
        case PlayerMode::Damage: return 0x73ba0;
        case PlayerMode::Vehicle: return 0x6e2ea;
        case PlayerMode::Portal: return 0x6e2ea;
        case PlayerMode::RecoverFall: return 0x733b4;
        case PlayerMode::RecoverGetUp: return 0x73450;
        case PlayerMode::RecoverJump: return 0x7348e;
    }
    return 0;
}
void request_player_crush(Player& p) {
    p.invulnerable=75;p.frame_address=(p.flags&1) ? 0x6f288 : 0x6f272;
    p.mode=PlayerMode::WaterHazard;p.walk_index=0;p.walk_timer=8;p.vx=p.vy=0;
    p.water_air=static_cast<uint16_t>(p.water_air)>>1;
    if(p.water_air==0)request_player_damage(p);
}
bool request_player_damage(Player& p, uint16_t damage_lock) {
    if (damage_lock || p.invulnerable != 0) return false;
    p.mode = PlayerMode::Damage; set_word(p.vy, -12);
    p.invulnerable = 150; p.frame_address = 0x6f230; p.death_timer = 100; p.sound_event = 0x17a;
    return true;
}
bool request_player_hit(Player& p, uint16_t reaction_sound, bool force_recovery, uint16_t damage_lock) {
    if (p.invulnerable != 0) return false;
    if (!(p.flags&8) && !force_recovery) return request_player_damage(p,damage_lock);
    p.vx=0; set_word(p.vy,-6); p.frame_address=0x6f230;
    p.mode=PlayerMode::RecoverFall; p.invulnerable=150; p.sound_event=reaction_sound;
    return true;
}
void step_player_horizontal(Player& p,const Assets& assets,Level& level,const InputState& in){horizontal(p,assets,level,in);}
void step_player_vertical(Player& p,const Assets& assets,Level& level,const InputState& in,const Vehicle* vehicle) {
    vertical(p,assets,level,in,false,vehicle);p.grounded=(p.flags&kGround)!=0;
}
void finish_player_tick(Player& p) {
    if (p.invulnerable > 0) --p.invulnerable;
    if (p.death_timer > 0) --p.death_timer;
}
void step_player(Player& p, const Assets& assets, Level& level, const InputState& in, int16_t caller_d1,const Vehicle* vehicle) {
    const uint16_t control=(in.fire ? 0 : 0x80)|(in.jump ? 1 : 0)|(in.down ? 2 : 0)|(in.left ? 4 : 0)|(in.right ? 8 : 0);
    p.direction_edges=static_cast<uint16_t>(control&~p.joystick)&15;p.joystick=control;
    p.fire_edge = in.fire && !p.fire_held; p.fire_held = in.fire; p.down_held = in.down;
    ++p.physics_tick; p.sound_event = 0;
    switch (p.mode) {
        case PlayerMode::Normal: update_normal(p, assets, level, in, caller_d1,vehicle); break;
        case PlayerMode::Current: current(p, assets, level, in,vehicle); break;
        case PlayerMode::CurrentExit: current_exit(p, assets, level, in,vehicle); break;
        case PlayerMode::WaterHazard:
            if (--p.walk_timer == 0) p.mode = PlayerMode::Normal;
            break;
        case PlayerMode::Damage: gravity(p, kOne, 8); p.y = add(p.y, p.vy); break;
        case PlayerMode::Launched: step_player_launch(p,assets,level); break;
        case PlayerMode::Transported: case PlayerMode::Captured: case PlayerMode::Vehicle: case PlayerMode::Portal: break;
        case PlayerMode::RecoverFall:
            vertical(p, assets, level, in,false,vehicle);
            if (p.flags&4) p.mode=PlayerMode::Normal;
            else if (p.flags&kGround) { p.mode=PlayerMode::RecoverGetUp; p.walk_index=p.walk_timer=0; p.sound_event=0x18c; }
            break;
        case PlayerMode::RecoverGetUp: {
            constexpr uint32_t frames[] = {0x6f1ee,0x6f204,0x6f21a,0x6f204,0x6f21a,0x6f204,0x6f21a,0x6f1ee,
                0x6f196,0x6f1ac,0x6f1c2,0x6f1d8,0x6f196,0x6f1ac,0x6f1c2,0x6f1d8,0x6f196,0x6f1ac,0x6f1c2,0x6f1d8};
            const bool finished=p.walk_index==19 && p.walk_timer==0;
            sequence(p,frames,20,3);
            if (finished) { p.frame_address=0x6f25c; p.mode=PlayerMode::RecoverJump; set_word(p.vy,-7); p.vx=0; }
            break;
        }
        case PlayerMode::RecoverJump:
            if ((static_cast<uint32_t>(p.vy)>>24)==0) p.frame_address=p.flags&1 ? 0x6ef70 : 0x6ef5a;
            vertical(p, assets, level, in,false,vehicle);
            if (p.flags&kGround) p.mode=PlayerMode::Normal;
            break;
    }
    p.grounded = (p.flags & kGround) != 0;
    p.facing_left = !(p.flags & 1);
}

void select_player_frame(Player& p) {
    bool skid_pose=false;
    if(!(p.flags&4) && p.grounded && !(p.joystick&12) && p.skid_ticks){
        if(!p.slope_vx && !p.vx && !((p.physics_tick-1)&7))p.sound_event=0x180;
        p.skid_ticks=static_cast<int16_t>(p.skid_ticks-1);skid_pose=(p.physics_tick-1)&4;
    }
    if (p.flags & 4) {
        constexpr uint32_t left[] = {0x6f0e6,0x6f0fc,0x6f112,0x6f128};
        constexpr uint32_t right[] = {0x6f13e,0x6f154,0x6f16a,0x6f180};
        sequence(p, p.facing_left ? left : right, 4, word(p.swim_phase) + 2);
        if (word(p.swim_phase) != 6) p.swim_phase = add(p.swim_phase, 0x4000);
    } else if (!p.grounded) {
        const int vy = p.vy >> 16;
        p.frame_address = p.facing_left ? 0x6efde : 0x6f062;
        if (vy > -2) {
            p.frame_address = p.facing_left ? 0x6f272 : 0x6f288;
            if (vy < 3) p.frame_address = p.facing_left ? 0x6f036 : 0x6f0ba;
        }
    } else if ((p.joystick&4) && !p.slope_vx && (static_cast<uint32_t>(p.vx)>>24)==0 && word(p.vx)!=0) {
        p.frame_address=0x6f288;
    } else if ((p.joystick&8) && !p.slope_vx && (static_cast<uint32_t>(p.vx)>>24)!=0 && word(p.vx)!=-1) {
        p.frame_address=0x6f272;
    } else if (p.vx == 0 && !(p.slope_vx && (p.joystick&12))) {
        p.frame_address = p.facing_left ? 0x6ef5a : 0x6ef70;
        if(skid_pose)p.frame_address-=44;
        if(p.slope_vx) {
            const bool negative=(static_cast<uint32_t>(p.slope_vx)>>24)!=0;
            p.frame_address=(p.flags&1) ? (negative?0x6ef9c:0x6efc8) : (negative?0x6efb2:0x6ef86);
        }
    } else if(!(p.joystick&12) && p.section==4 && !(p.upgrades&32)) {
        p.frame_address=p.facing_left?0x6ef5a:0x6ef70;
        if(skid_pose)p.frame_address-=44;
        if(p.slope_vx){
            const bool negative=(static_cast<uint32_t>(p.slope_vx)>>24)!=0;
            p.frame_address=(p.flags&1)?(negative?0x6ef9c:0x6efc8):(negative?0x6efb2:0x6ef86);
        }
    } else {
        // Tables at 0x72ac4 / 0x72ae0; helper 0x6e2ec with D0.w=1.
        p.frame_address = (p.facing_left ? 0x6efde : 0x6f062) + 22 * p.walk_index;
        if (p.walk_timer != 0) --p.walk_timer;
        else { p.walk_timer = 1; p.walk_index = (p.walk_index + 1) % 6; }
        p.idle_ticks=p.idle_index=0;
        if(!((p.physics_tick-1)&1))p.skid_ticks=static_cast<int16_t>(p.skid_ticks+1);
    }
}

}  // namespace pinkie
