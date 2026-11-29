#pragma once
#include "player.hpp"
#include "original_random.hpp"
namespace pinkie {
enum class ContactBox { Small32, Large48 };
// Original word subtraction followed by unsigned range test; caller supplies
// global frame phase and scene gate, not the player's local mode.
bool contact(const Player& player,int x,int y,uint32_t tick,uint16_t scene_gate=0,ContactBox box=ContactBox::Large48);
bool enemy_contact(const Player& player,int x,int y,uint32_t tick,bool visible,uint16_t scene_gate=0,uint32_t handler=0);
bool apply_contact_damage(Player& player,OriginalRandom& random,bool force_recovery=false,uint16_t damage_lock=0);
bool idle_random_visit(OriginalRandom& random,uint32_t tick,bool suspension_active,uint16_t charge=0);
bool life_contact(Player& player,int x,int y,uint32_t frame,uint32_t tick,uint16_t scene_gate=0);
struct PatrolEnemy {
    int32_t x=0,y=0,vx=0,vy=0;
    uint32_t flags=0x84000000,frame=0x701ea;
    int16_t left=0,right=0;
    int animation_index=0,animation_delay=0;
    uint16_t attack=0;
};
PatrolEnemy spawn_patrol_enemy(int x,int y);
void step_patrol_enemy(PatrolEnemy& enemy,uint32_t tick);
bool step_tail_enemy(PatrolEnemy& enemy,uint32_t tick,uint8_t type,bool visible=false);
}
