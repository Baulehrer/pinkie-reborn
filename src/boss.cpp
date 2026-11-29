#include "boss.hpp"
#include "player.hpp"
#include <algorithm>
namespace pinkie {
void enforce_boss_damage(Player& player){
    if(player.mode!=PlayerMode::Damage && player.invulnerable){player.invulnerable=0;request_player_damage(player);}
}
void finish_boss_player_tick(Player& player,unsigned section){
    if(section==2 && player.invulnerable>0)--player.invulnerable;
    if(player.death_timer>0)--player.death_timer;
}

BossMotion boss_motion(const BossArena& arena){
    BossMotion state;state.visual_x=arena.visual_x;state.visual_y=arena.visual_y;
    state.phase=arena.phase;state.next_phase=arena.next_phase;state.delay=arena.delay;return state;
}
void advance_boss_offsets(BossMotion& s){
    s.visual_x=static_cast<int16_t>(uint16_t(s.visual_x)+uint16_t(s.vx));
    s.visual_y=static_cast<int16_t>(uint16_t(s.visual_y)+uint16_t(s.vy));
    s.offset_x=static_cast<int16_t>(uint16_t(s.offset_x)-uint16_t(s.vx));
    s.offset_y=static_cast<int16_t>(uint16_t(s.offset_y)-uint16_t(s.vy));
}
bool step_boss_wait(BossMotion& s){
    if(s.phase!=0x6c230)return false;
    if(!--s.delay)s.phase=s.next_phase;
    return true;
}
Camera boss_actor_camera(int x){return {std::clamp<int>(static_cast<int16_t>(uint16_t(x)-208),0,640),32};}
int boss_vertical_camera(int y){return std::clamp<int>(static_cast<int16_t>(uint16_t(y)-80),0,768);}
}
