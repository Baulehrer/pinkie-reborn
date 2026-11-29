#include "shop_entry.hpp"
namespace pinkie {
namespace {
void word(int32_t& value,int high){value=static_cast<int32_t>((uint32_t(uint16_t(high))<<16)|(uint32_t(value)&65535));}
}
void ShopEntrySequence::begin(Player& p,ShopExitSequence& scene){
    *this={};active=true;scene={};
    const ObjectRecord marker{1,656,160,{0}};
    init_vehicle(scene.vehicle,marker);
    scene.portal.begin_entry(marker,p,scene.vehicle);
    scene.vehicle.anchor_x=scene.vehicle.anchor_y=scene.vehicle.target_x=scene.vehicle.target_y=0;
    scene.vehicle.resting_wheel=0;
    scene.vehicle.handler=0x6e2ea;scene.view_x=665;p.physics_tick=0;
}
void ShopEntrySequence::step(Player& p,ShopExitSequence& scene,const Assets& assets,Level& level,const InputState& input){
    if(!active)return;
    const auto tick=p.physics_tick;
    const uint16_t control=(input.fire?0:0x80)|(input.jump?1:0)|(input.down?2:0)|(input.left?4:0)|(input.right?8:0);
    p.joystick=control;p.sound_event=0;
    p.physics_tick=tick+1;
    if(player_handler==0x6cef8){
        select_player_frame(p);
        if(++walk_counter==10){
            player_handler=0x72fa6;p.physics_tick=tick;
            step_player(p,assets,level,input);active=false;
        }else{
            word(p.vx,-4);word(p.x,(p.x>>16)-4);
            step_player_vertical(p,assets,level,input);
        }
        scene.view_x=p.x>>16;
    }
    // Same ceiling correction as the shop loop, before the fixed actor passes.
    if(static_cast<int16_t>(uint32_t(p.y)>>16)<=6 || (uint32_t(p.y)>>24)==255){
        p.jump_ticks=p.forced_jump_ticks=0;word(p.y,7);p.vy=0;
    }
    const bool occupied_before=scene.vehicle.active;
    scene.portal.step(p,scene.vehicle,tick);
    if(!occupied_before && scene.vehicle.active){scene.vehicle.handler=0x6ce4c;counter=0;}
    auto& v=scene.vehicle;
    switch(v.handler){
    case 0x6ce4c:
        select_shop_vehicle_pose(v,p,control);
        if(++counter==60){v.handler=0x6ce78;counter=43;}
        break;
    case 0x6ce78:
        if(!--counter){v.handler=0x6ceb4;walk_counter=0;}
        word(v.x,(v.x>>16)-4);word(v.vx,-4);
        select_shop_vehicle_pose(v,p,control);scene.view_x=v.x>>16;
        break;
    case 0x6ceb4:
        if(++counter==25){
            exit_vehicle(v,p);player_handler=0x6cef8;
            word(p.x,493);word(p.y,32);v.handler=0x6cef6;
        }
        break;
    default:break;
    }
}
}
