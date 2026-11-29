#pragma once
#include "walker.hpp"
namespace pinkie {
struct Hunter {
    int32_t x=0,y=0,vx=0;
    int left=0,right=0,timer=0,visibility_grace=0,phase=0;
    uint8_t config=0;
    bool rightward=false,active=true;
    uint32_t frame=0x70662;
};
inline Hunter spawn_hunter(const ObjectRecord& record){
    Hunter actor;actor.x=record.px*kOne;actor.y=(record.py-16)*kOne;
    if(record.payload.size()>0)actor.rightward=record.payload[0]!=0;
    if(record.payload.size()>1)actor.left=record.payload[1]*16+64;
    if(record.payload.size()>2)actor.right=record.payload[2]*16+64;
    if(record.payload.size()>3)actor.config=record.payload[3];
    return actor;
}
struct HunterResult {bool damage=false;int blast_cell=-1;std::optional<WalkerShot> shot;};
HunterResult step_hunter(Hunter& actor,Player& player,const Assets& assets,const Level& level,uint32_t tick,bool visible,uint16_t gate);
}
