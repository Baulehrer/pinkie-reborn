#include "shop_exit.hpp"
namespace pinkie {
namespace {
void word(int32_t& value,int high){value=static_cast<int32_t>((uint32_t(uint16_t(high))<<16)|(uint32_t(value)&65535));}
}
void ShopExitSequence::reset(){
    *this={};ObjectRecord marker{1,656,160,{0}};
    init_vehicle(vehicle,marker);word(vehicle.x,493);vehicle.handler=0x6cef6;
    vehicle.vx=-4*kOne;vehicle.body_frame=0x6f666;
    vehicle.anchor_x=493;vehicle.anchor_y=159;vehicle.target_x=493;vehicle.target_y=142;
    vehicle.wheel_index=66;vehicle.resting_wheel=vehicle.wheel_frame=0x6f72c;
    view_x=493;
}
void ShopExitSequence::begin(Player& player){
    view_x=player.x>>16;handler=0x6cf3e;counter=0;vehicle.handler=handler;
    player.mode=PlayerMode::Vehicle;player.frame_address=0x6eca6;
    word(player.x,20000);word(player.y,20000);player.air_ticks=player.skid_ticks=0;player.water_air=480;
}
bool ShopExitSequence::step(Player& player,uint16_t control){
    if(!handler)return false;
    // Fixed portal actors run before the vehicle group in the shop loop.
    if(timeout){
        portal.step(player,vehicle,portal_tick++);
        handler=vehicle.handler=0x6e2ea;
        return --timeout==0;
    }
    if(handler==0x6cf3e){
        if(++counter==25){counter=43;vehicle.flags|=1;handler=0x6cf6c;}
    }else if(handler==0x6cf6c){
        const bool portal_start=--counter==0;
        if(portal_start){
            handler=0x6cfc6;counter=0;
            // 0x77cae observes the vehicle temporarily shifted by (+4,+48).
            word(vehicle.x,(vehicle.x>>16)+4);
            portal.begin_exit((vehicle.y>>16)+48,player,vehicle);
            word(vehicle.x,(vehicle.x>>16)-4);
            timeout=99;portal_tick=1;handler=0x6e2ea;
        }
        word(vehicle.x,(vehicle.x>>16)+4);word(vehicle.vx,4);
        select_shop_vehicle_pose(vehicle,player,control);
        view_x=vehicle.x>>16;
    }
    vehicle.handler=handler;
    return false;
}
}
