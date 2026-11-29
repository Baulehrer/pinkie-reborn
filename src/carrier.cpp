#include "carrier.hpp"
namespace pinkie {
namespace {
int word(int32_t value){return static_cast<int16_t>(uint32_t(value)>>16);}
void set_word(int32_t& value,int high){value=static_cast<int32_t>((uint32_t(uint16_t(high))<<16)|(uint32_t(value)&65535));}
bool approach(int32_t& position,int target){
    const int aligned=word(position)&~15;
    if(aligned==target)return true;
    set_word(position,word(position)+(aligned<target?4:-4));
    return false;
}
}
void step_carrier(Carrier& a,Player& p,const Assets& assets,const Level& level,uint32_t tick,bool visible){
    if(!(tick&1)){a.frame+=22;if(a.frame==0x7055a)a.frame=0x70502;}
    auto follow=[&](){
        set_word(p.x,word(a.x));set_word(p.y,word(a.y)+20);
        p.portal_view_x=word(a.x);p.portal_view_y=word(a.y)+32;
    };
    if(a.phase==1){
        if(!--a.timer)a.phase=2;
        follow();return;
    }
    if(a.phase==2 || a.phase==4){
        const bool returning=a.phase==4;
        const bool x_done=approach(a.x,returning?a.origin_x:a.target_x);
        const bool y_done=approach(a.y,returning?a.origin_y:a.target_y);
        if(x_done && y_done){
            if(returning){
                set_word(a.x,a.origin_x);set_word(a.y,a.origin_y);a.phase=0;
            }else{
                p.sound_event=0xba;p.mode=PlayerMode::Normal;p.portal_camera=false;
                p.vx=p.vy=0;p.jump_ticks=0;a.phase=3;a.timer=25;
            }
        }
        if(!returning)follow();
        return;
    }
    if(a.phase==3){if(!--a.timer)a.phase=4;return;}
    auto probe=[&](int dx,int dy){
        const int col=(word(a.x)+dx-64)>>4,row=(word(a.y)+dy)>>4;
        return col>=0 && row>=0 && col<level.w && row<level.h?assets.collision_flags(level.ids[row*level.w+col]):0;
    };
    if(!a.vertical){
        const int direction=a.rightward?1:-1;
        a.vx=static_cast<int32_t>(uint32_t(a.vx)+uint32_t(direction*0x8000));
        int32_t speed=direction<0?static_cast<int32_t>(0u-uint32_t(a.vx)):a.vx;
        if((speed>>16)==1 || (speed>>16)==2)speed=kOne;
        a.vx=direction<0?static_cast<int32_t>(0u-uint32_t(speed)):speed;
        a.x=static_cast<int32_t>(uint32_t(a.x)+uint32_t(a.vx));
        if(a.vx<0 && word(a.x)<a.low)a.rightward=true;
        else if(a.vx>=0 && word(a.x)>a.high)a.rightward=false;
        if(probe(a.vx<0?0:32,12)){a.vx=static_cast<int32_t>(0u-uint32_t(a.vx));a.rightward=!a.rightward;}
    }else{
        const int terminal=a.downward?2:-2,amount=a.downward?0x2000:-0x2000;
        a.vy=word(a.vy)==terminal?terminal*kOne:static_cast<int32_t>(uint32_t(a.vy)+uint32_t(amount));
        a.y=static_cast<int32_t>(uint32_t(a.y)+uint32_t(a.vy));
        if(a.vy<0 && word(a.y)<a.low)a.downward=true;
        else if(a.vy>=0 && word(a.y)>a.high)a.downward=false;
        if(probe(16,a.vy<0?0:32)){a.vy=static_cast<int32_t>(0u-uint32_t(a.vy));a.downward=!a.downward;}
    }
    if(!visible)return;
    if(!(tick&15))p.sound_event=0x96;
    if(p.invulnerable || uint16_t(word(a.x)+16-word(p.x))>=40)return;
    if(uint16_t(word(p.y)+23-word(a.y))<12){
        p.sound_event=0x7e;set_word(p.vy,p.joystick&1?-16:-10);
    }else if(uint16_t(word(a.y)+40-word(p.y))<24 && p.mode!=PlayerMode::Captured){
        p.sound_event=0xba;set_word(a.x,word(p.x));set_word(a.y,word(p.y)-32);
        p.mode=PlayerMode::Captured;p.portal_camera=true;
        p.portal_view_x=word(p.x);p.portal_view_y=word(p.y);
        a.phase=1;a.timer=12;
    }
}
}
