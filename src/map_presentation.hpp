#pragma once
#include "assets.hpp"
#include "campaign.hpp"
#include "camera.hpp"
#include "display.hpp"
#include "map_motion.hpp"
namespace pinkie {
struct MapSpark {uint32_t frame=0x6eca6;int x=0,y=0;};
// Original stage-return flag, separate from the parked-vehicle checkpoint.
struct MapFlag {
    bool visible=false,falling=false,hide_markers=false;
    uint32_t frame=0x83f60;
    int x=0,y=0,target_y=0;
    unsigned landed_ticks=0;
    void place(int px,int py){*this={};visible=true;x=px;y=target_y=py;}
    void drop(int px,int py,bool hide=false){place(px,py);falling=true;hide_markers=hide;y-=84;}
    uint16_t step(uint32_t clock);
};
struct MapPresentation {
    int section=-1,opening_node=0;
    uint32_t clock=0;
    unsigned walk_index=0,boarding_index=0;
    Camera boarding_anchor{};
    MapFlag flag;
    DisplayPalette palette;
    bool boarding() const {return boarding_index!=0;}
    void begin_boarding(MapMotion& cursor,bool& on_foot);
    void step_boarding(MapMotion& cursor,bool& on_foot);
    uint32_t marker_frame=0x83ec6;
    Level level;
    std::array<uint8_t,240> graphics{};
    std::array<size_t,4> progress{};
    std::array<MapSpark,31> sparks{};
    bool busy() const {return opening_node!=0 || flag.falling;}
    void reset(const LevelMapArtwork& art,const Campaign& campaign,int section,int opening,uint32_t tick);
    void open(int node);
    uint16_t step(const LevelMapArtwork& art,OriginalRandom& random);
    void walk(const MapMotion& cursor,bool on_foot);
    void stationary(const MapMotion& cursor,bool on_foot){marker_frame=on_foot?cursor.foot_frame:cursor.car_frame;}
};
}
