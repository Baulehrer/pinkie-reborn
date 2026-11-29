#pragma once
#include "player.hpp"
namespace pinkie {
struct Carrier {
    int32_t x=0,y=0,vx=0,vy=0;
    int origin_x=0,origin_y=0,target_x=0,target_y=0,low=0,high=0,phase=0,timer=0;
    bool vertical=false,rightward=false,downward=false;
    uint32_t frame=0x70502;
};
inline Carrier spawn_carrier(const ObjectRecord& record){
    Carrier a;a.x=record.px*kOne;a.y=record.py*kOne;a.origin_x=record.px&~15;a.origin_y=record.py&~15;
    a.vertical=record.type==11;
    auto parameter=[&](size_t i){return i<record.payload.size()?record.payload[i]:0;};
    a.rightward=parameter(0)!=0;
    a.low=parameter(1)*16+(a.vertical?0:64);a.high=parameter(2)*16+(a.vertical?0:64);
    a.target_x=parameter(3)*16+64;a.target_y=parameter(4)*16;
    return a;
}
void step_carrier(Carrier& actor,Player& player,const Assets& assets,const Level& level,uint32_t tick,bool visible);
}
