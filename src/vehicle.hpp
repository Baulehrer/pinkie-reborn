#pragma once
#include "player.hpp"
#include "fixed_parts.hpp"
#include <array>

namespace pinkie {
struct VehicleAmbientVisit {bool suspended=false;uint16_t charge=0;uint32_t player_frame=0,body_frame=0;};
struct WeaponPart {uint32_t frame=0x6eca6;int16_t x=0,y=0;};
// Driving, upgrades, support and shared weapon/egg hatch.
struct Vehicle {
    bool active = false;
    bool ambient_visit = false;
    std::vector<VehicleAmbientVisit> ambient_visits;
    bool checkpoint_has_x=false;
    uint16_t upgrades=0;
    int section=0;
    int16_t charge=0;
    int pose_bounce=0;
    uint16_t ambient_charge=0;
    bool ambient_suspended=false;
    int32_t x=0,y=0,vx=0,vy=0,slope_vx=0,slope_vy=0;
    uint32_t flags=0,handler=0x74006;
    uint32_t body_frame=0x6f876,wheel_frame=0x6f700,lower_frame=0x6f7f2;
    uint32_t resting_wheel=0x6f700;
    int wheel_index=0,wheel_delay=0,wheel_reload=0;
    uint16_t water_anim_index=0,water_anim_delay=0;
    int32_t idle_phase=0;
    int bounce=0,bounce_index=-1;
    int anchor_x=0,anchor_y=0,target_x=0,target_y=0;
    uint32_t flap_frame=0x6eca6,flap_handler=0x6e2ea;
    int flap_index=0,flap_delay=0,flap_x=0,flap_y=0;
    uint16_t weapon_index=0;
    std::array<WeaponPart,3> weapon_parts{};
    int16_t bridge_left=0,bridge_right=0,bridge_status=0;
    int stationary_up=0,extension=0,selection=0;
    bool wheel_visible=false;
    int camera_vs=0;
    std::vector<std::pair<int,int>> shaft;
    int delivered=0;
    uint8_t remaining_mask=7;
};
inline std::pair<int,int> view_target(const Vehicle& vehicle,const Player& player) {
    if((player.mode==PlayerMode::Portal || player.mode==PlayerMode::Captured || player.mode==PlayerMode::Transported || player.mode==PlayerMode::Launched) && player.portal_camera)return {player.portal_view_x,player.portal_view_y};
    return (player.mode==PlayerMode::Vehicle || (player.mode==PlayerMode::Portal && player.frame_address==0x6eca6)) ? std::pair<int,int>{vehicle.x>>16,vehicle.y>>16} : std::pair<int,int>{player.x>>16,player.y>>16};
}
void init_vehicle(Vehicle& vehicle, const ObjectRecord& marker, uint8_t remaining_mask=7);
bool board_vehicle(Vehicle& vehicle, Player& player);
void exit_vehicle(const Vehicle& vehicle, Player& player);
void select_shop_vehicle_pose(Vehicle& vehicle,const Player& player,uint16_t control);
void select_vehicle_charge_pose(Vehicle& vehicle,uint32_t tick);
void charge_vehicle_jump(Vehicle& vehicle,Player& player,uint16_t control);
void step_vehicle_horizontal(Vehicle& vehicle,Player& player,const Assets& assets,const Level& level,uint16_t control);
void step_vehicle(Vehicle& vehicle, Player& player, const Assets& assets, Level& level,FixedParts* fixed=nullptr);
void step_vehicle_flap(Vehicle& vehicle);
void open_vehicle_flap(Vehicle& vehicle);
void close_vehicle_flap(Vehicle& vehicle);
}
