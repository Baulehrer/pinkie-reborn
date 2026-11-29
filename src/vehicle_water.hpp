#pragma once
#include "vehicle.hpp"
namespace pinkie {
// Entry gate 0x741ce and wheel/propeller sequence from 0x73d8c.
void enter_vehicle_water(Vehicle& vehicle,Player& player,const Assets& assets,const Level& level);
bool animate_vehicle_water(Vehicle& vehicle,Player& player);
}
