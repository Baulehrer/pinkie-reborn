#pragma once
#include <cstdint>
namespace pinkie {
// Original shared parameter setup 0x729fc. Section index is zero based.
struct MovementParameters {
    int32_t foot_accel=0x6000,foot_drag=0x6000;
    int32_t vehicle_accel=0x8000,vehicle_drag=0x8000;
    int vehicle_limit=6;
};
inline MovementParameters movement_parameters(uint16_t upgrades,int section,bool water_vehicle=false){
    MovementParameters p;
    if(upgrades&64)p.vehicle_limit=8;
    if(section==4 && !(upgrades&32)){
        p.foot_accel=p.vehicle_accel=0x3000;p.foot_drag=p.vehicle_drag=0x1000;
    }
    if(water_vehicle)p.vehicle_accel=p.vehicle_drag=0x4000;
    return p;
}
}
