#include "idle.hpp"
namespace pinkie {
void step_idle_pose(Player& p,uint32_t tick) {
    if(p.flags&8)return;
    if(p.idle_ticks==625) {
        if(p.idle_index==8)p.idle_index=0;
        p.frame_address=0x6f322+22*p.idle_index+((p.flags&1)?176:0);
        if(!(tick&3))++p.idle_index;
    } else p.idle_ticks=static_cast<int16_t>(p.idle_ticks+1);
}
void IdleOverlay::visit(const Player& p,const Vehicle& car,OriginalRandom& random,uint32_t tick,uint16_t charge,int suspension,uint32_t player_frame,uint32_t body_frame) {
    if(!idle_random_visit(random,tick,suspension<0?car.bounce_index>=0:bool(suspension),charge))return;
    uint32_t target=player_frame?player_frame:p.frame_address;
    bool on_vehicle=target==0x6eca6;
    uint32_t glyph=0;int xoff=0,yoff=1;
    if(!on_vehicle && p.idle_ticks==625)return;
    if(on_vehicle) {
        target=body_frame?body_frame:car.body_frame;yoff=-12;
        if(target==0x6f666 || target==0x6f692 || target==0x6f6a8){glyph=0x6ecdc;xoff=6;}
        if(target==0x6f67c || target==0x6f6be || target==0x6f6d4){glyph=0x6ecf2;xoff=10;}
    } else {
        if(target==0x6ef9c || target==0x6efc8 || target==0x6ef70){glyph=0x6ecf2;xoff=9;}
        if(target==0x6ef86 || target==0x6efb2 || target==0x6ef5a){glyph=0x6ecdc;xoff=6;}
    }
    if(!glyph)return;
    frame=glyph;dx=xoff;dy=yoff;vehicle=on_vehicle;target_frame=target;timer=4;
    x=on_vehicle?car.x:p.x;y=on_vehicle?car.y:p.y;
}
void IdleOverlay::update(const Player& p,const Vehicle& car) {
    if(!active())return;
    if(car.bounce_index>=0 || target_frame!=(vehicle?car.body_frame:p.frame_address)) {frame=0xffffffff;return;}
    x=vehicle?car.x:p.x;y=vehicle?car.y:p.y;
    timer=static_cast<int16_t>(timer-1);
    if(!timer)frame=0xffffffff;
}
}
