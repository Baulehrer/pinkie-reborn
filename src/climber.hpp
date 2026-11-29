#pragma once
#include "walker.hpp"
#include <array>
namespace pinkie {
struct ClimberNode {
    int32_t x=0,y=0,vx=0,vy=0;
    uint32_t frame=0x7055a,handler=0x79818,next=0,flags=0;
    uint16_t timer=0,stun=0,offset=0;
    int origin_y=0,chain_cell=-1;
    uint8_t saved_count=0,chain_phase=0;
    std::array<uint8_t,256> saved{};
};
struct Climber {
    ClimberNode body,head;
    WalkerShot orb;
    int left=0,right=0;
    uint8_t config=0;
    bool head_active=true,orb_spawned=false;
};
Climber spawn_climber(const ObjectRecord& record);
struct ClimberResult {bool damage=false,new_orb=false;std::vector<WalkerShot> shots;};
ClimberResult step_climber(Climber& actor,bool head,Player& player,const Assets& assets,Level& level,uint32_t tick,Vehicle* vehicle=nullptr);
bool step_climber_orb(Climber& actor,Player& player,const Assets& assets,const Level& level,uint32_t tick,uint16_t gate);
}
