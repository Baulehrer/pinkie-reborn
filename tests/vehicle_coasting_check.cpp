#include "vehicle.hpp"
#include <stdexcept>
int main(){
    using namespace pinkie;
    auto check=[](bool ok){if(!ok)throw std::runtime_error("vehicle coasting regression");};
    Assets assets;Level empty;Player player;
    for(int direction:{-1,1}){
        for(int motion:{-1,1}){
        Vehicle car;car.vx=motion*6*kOne;car.x=200*kOne;
        car.slope_vx=direction*0x4000;car.slope_vy=direction*6;
        for(int tick=0;tick<200;++tick)step_vehicle_horizontal(car,player,assets,empty,0x80);
        check(car.vx==0);
        const auto settled=car.x;
        for(int tick=0;tick<40;++tick)step_vehicle_horizontal(car,player,assets,empty,0x80);
        check(car.vx==0 && car.x==settled);
        }
        // Acceleration with held controls is unaffected by coasting friction.
        Vehicle driven;driven.slope_vx=direction*0x4000;driven.slope_vy=direction*6;
        step_vehicle_horizontal(driven,player,assets,empty,direction<0?0x84:0x88);
        check(driven.vx==direction*0xc000);
    }
    Vehicle flat;flat.vx=kOne;step_vehicle_horizontal(flat,player,assets,empty,0x80);
    check(flat.vx==0x8000);
    Vehicle ice;ice.section=4;ice.vx=kOne;
    step_vehicle_horizontal(ice,player,assets,empty,0x80);check(ice.vx==0xf000);
}
