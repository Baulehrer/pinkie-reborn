#pragma once
#include "vehicle.hpp"
namespace pinkie {
void trigger_vehicle_weapon(Vehicle& vehicle,Player& player,uint16_t control,bool fire_edge);
void step_vehicle_weapon(Vehicle& vehicle,Player& player,const Assets& assets,Level& level);
}
