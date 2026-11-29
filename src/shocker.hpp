#pragma once
#include "walker.hpp"
#include <vector>
namespace pinkie {
struct Shocker {
    int32_t x=0,y=0,velocity=0;
    int low=0,high=0;
    bool vertical=false,direction=false;
    uint8_t config=0;
    uint32_t frame=0x7094e;
};
inline Shocker spawn_shocker(const ObjectRecord& record){
    Shocker a;a.x=record.px*kOne;a.y=record.py*kOne;a.vertical=record.type==18;
    auto parameter=[&](size_t i){return i<record.payload.size()?record.payload[i]:0;};
    a.direction=parameter(0)!=0 && !a.vertical;a.low=parameter(1)*16+(a.vertical?0:64);
    a.high=parameter(2)*16+(a.vertical?0:64);a.config=parameter(3);return a;
}
struct ShockerResult {int blast_cell=-1;std::vector<WalkerShot> shots;};
ShockerResult step_shocker(Shocker& actor,Player& player,const Assets& assets,const Level& level,uint32_t tick,bool visible,uint16_t gate);
}
