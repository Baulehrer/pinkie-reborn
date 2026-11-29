#pragma once
#include "player.hpp"
#include "camera.hpp"

namespace pinkie {
struct Marker {
    ObjectRecord source;
    uint16_t countdown=0, timer=0;
    int phase=0;
    int32_t x=0,y=0,vx=0,vy=0;
    uint32_t flags=0,frame=0;
    size_t cell=0;
};
void initialize_marker(Marker& marker,const ObjectRecord& record);
bool marker_due(Marker& marker,const ObjectRecord& record,Camera camera);
void spawn_marker(Marker& marker,const ObjectRecord& record,Level& level,int section);
bool update_marker(Marker& marker,Player& player,Level& level,uint32_t tick,int section);
}
