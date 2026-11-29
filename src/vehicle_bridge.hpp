#pragma once
#include "vehicle.hpp"
namespace pinkie {
bool bridge_handler(uint32_t handler);
void build_vehicle_bridge(Vehicle& vehicle,const Assets& assets,const Level& level,FixedParts& parts);
void step_vehicle_bridge(Vehicle& vehicle,Player& player,const Assets& assets,const Level& level,FixedParts& parts);
}
