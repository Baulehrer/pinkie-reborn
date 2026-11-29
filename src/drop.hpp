#pragma once
#include "walker.hpp"
namespace pinkie {
struct DropZone {
    int left=0,top=0,right=0,bottom=0;
    uint8_t countdown=0,period=0;
    bool splitting=false;
};
DropZone spawn_drop_zone(const ObjectRecord& record);
std::optional<WalkerShot> step_drop_zone(DropZone& zone,Player& player,OriginalRandom& random,int camera_x,int camera_y);
bool step_drop_child(WalkerShot& actor,Player& player,const Assets& assets,const Level& level,ShotResult& result);
}
