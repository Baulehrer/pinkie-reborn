#pragma once
#include <optional>
#include <vector>
#include "contacts.hpp"
#include "vehicle.hpp"
namespace pinkie {
struct WalkerAttachment {
    int32_t x=0,y=0;
    uint32_t frame=0,handler=0,flags=0x80000000;
    uint16_t timer=0;
    bool active=false;
};
struct Walker {
    int32_t x=0,y=0,vx=0,vy=0,slope_vx=0,slope_vy=0;
    uint32_t frame=0x6ff6c,handler=0x765b8,flags=0,jump_script=0;
    int16_t index=0,delay=0,left=0,right=0,stun=0;
    uint16_t attack=0;
    uint8_t config=0,shot_flags=0,attachment=0,jump_phase=0;
    WalkerAttachment part;
};
struct WalkerShot {
    int32_t x=0,y=0,vx=0,vy=0,slope_vx=0,slope_vy=0;
    uint32_t frame=0x700a0,handler=0x76b22,flags=0x80000000;
    int16_t index=0,delay=0,bounce=-4;
    uint16_t timer=250;
    bool active=true,born_this_tick=true;
};
Walker spawn_walker(const ObjectRecord& record);
struct WalkerResult {bool damaged=false;std::optional<WalkerShot> shot;};
WalkerResult step_walker(Walker& actor,Player& player,const Assets& assets,const Level& level,OriginalRandom& random,uint32_t tick,Vehicle* vehicle=nullptr);
void step_walker_attachment(Walker& actor,Player& player,const Assets& assets);
struct ShotResult {std::vector<WalkerShot> spawned;bool damaged=false;std::optional<WalkerShot> trail;int blast_cell=-1;};
ShotResult step_walker_shot(WalkerShot& shot,Player& player,const Assets& assets,const Level& level,OriginalRandom& random,uint32_t tick,uint16_t scene_gate=0);
void start_block_explosion(Level& level,Player& player,int cell);
void step_block_explosions(Level& level,Player& player,const Assets& assets);
}
