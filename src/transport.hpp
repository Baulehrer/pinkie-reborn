#pragma once
#include "walker.hpp"
namespace pinkie {
struct Transport {
    int32_t x=0,y=0,vx=0;
    int left=0,right=0,origin=0,destination=0;
    bool rightward=false,launch_right=false;
    uint8_t phase=0;
    uint16_t timer=0,part_index=0,part_delay=0;
    uint32_t frame=0x703b8;
    WalkerAttachment part;
};
Transport spawn_transport(const ObjectRecord& record);
void step_transport(Transport& actor,Player& player,const Assets& assets,Level& level,uint32_t tick);
void step_transport_part(Transport& actor);
void step_player_launch(Player& player,const Assets& assets,Level& level);
}
