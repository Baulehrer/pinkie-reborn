#include "vehicle_bridge.hpp"
#include <algorithm>
namespace pinkie {
namespace {
int word(int32_t v){return static_cast<int16_t>(uint32_t(v)>>16);}
void set_word(int32_t& v,int w){v=static_cast<int32_t>((uint32_t(uint16_t(w))<<16)|(uint32_t(v)&65535));}
int collision(const Assets& assets,const Level& level,int x,int y) {
    const int col=(uint16_t(x)>>4)-4,row=uint16_t(y)>>4;
    if(col<0 || col>=level.w || row>=level.h)return 0;
    return assets.collision_flags(level.ids[row*level.w+col]);
}
void clear(FixedParts& parts){for(auto& a:parts.actors)a.frame=0x6eca6;}
}
bool bridge_handler(uint32_t h) {
    return h==0x74bae || h==0x74be2 || h==0x74ca0 || h==0x74d06 || h==0x74d54 || h==0x74da4;
}
void build_vehicle_bridge(Vehicle& v,const Assets& assets,const Level& level,FixedParts& parts) {
    clear(parts);
    int x=static_cast<int16_t>(v.target_x+8-(uint16_t(v.bridge_left)&15));
    const int y=static_cast<int16_t>(v.target_y+2);
    const int left=std::min<int>(uint16_t(v.bridge_left)>>4,13);
    for(int i=0;i<=left;++i) {
        auto& part=parts.actors[i];part.frame=0x6fbd0;set_word(part.x,x);set_word(part.y,y);
        if(collision(assets,level,x,y)==1){v.bridge_status|=1;break;}
        x=static_cast<int16_t>(x-16);
    }
    x=static_cast<int16_t>(v.target_x+8+(uint16_t(v.bridge_right)&15));
    const int first=(uint16_t(v.bridge_left)>>4)+1;
    for(int i=0;i<=(uint16_t(v.bridge_right)>>4) && first+i<14;++i) {
        auto& part=parts.actors[first+i];part.frame=0x6fbd0;set_word(part.x,x);set_word(part.y,y);
        if(collision(assets,level,x+15,y)==1){v.bridge_status|=2;break;}
        x=static_cast<int16_t>(x+16);
    }
}
void step_vehicle_bridge(Vehicle& v,Player& p,const Assets& assets,const Level& level,FixedParts& parts) {
    const auto tick=p.physics_tick-1;
    switch(v.handler) {
    case 0x74bae:
        if(!(tick&1)){if(v.lower_frame==0x6f860)v.handler=0x74be2;else v.lower_frame+=22;}break;
    case 0x74be2:
        if(!(tick&3))p.sound_event=0xc;
        v.bridge_status=0;build_vehicle_bridge(v,assets,level,parts);
        if(!(v.bridge_status&1))v.bridge_left=static_cast<int16_t>(v.bridge_left+4);
        if(!(v.bridge_status&2))v.bridge_right=static_cast<int16_t>(v.bridge_right+4);
        if(v.bridge_status==3) {
            v.handler=0x74d54;
            if(v.extension>31){v.extension=31;v.anchor_y=static_cast<int16_t>(v.target_y+203);}
            v.extension=uint16_t(v.extension)>>1;
        } else if(static_cast<int16_t>(v.bridge_left+v.bridge_right)>192) {
            v.handler=0x74ca0;v.bridge_left&=~15;v.bridge_right&=~15;v.vy=0;
        }break;
    case 0x74ca0:
        if(!(tick&3))p.sound_event=0x12;
        build_vehicle_bridge(v,assets,level,parts);
        if(v.bridge_left || v.bridge_right) {
            if(v.bridge_left)v.bridge_left=static_cast<int16_t>(v.bridge_left-16);
            if(v.bridge_right)v.bridge_right=static_cast<int16_t>(v.bridge_right-16);
        } else {v.handler=0x74d06;p.sound_event=0x18;}break;
    case 0x74d06:
        if(!(tick&3)) {
            if(v.lower_frame==0x6f81e){clear(parts);v.handler=v.extension?0x746fe:0x74006;}
            else v.lower_frame-=22;
        }break;
    case 0x74d54:
        if(!(tick&3))p.sound_event=0x12;
        v.lower_frame=0x6f860;
        if(v.extension){--v.extension;v.anchor_y=static_cast<int16_t>(v.anchor_y-12);}
        else {v.handler=0x74da4;v.shaft.clear();}break;
    case 0x74da4: {
        v.anchor_x=word(v.x);v.anchor_y=static_cast<int16_t>(word(v.y)+47);
        v.target_x=word(v.x);v.target_y=static_cast<int16_t>(word(v.y)+30);
        auto move=[&](int dx){set_word(v.x,word(v.x)+dx);v.anchor_x=static_cast<int16_t>(v.anchor_x+dx);v.target_x=static_cast<int16_t>(v.target_x+dx);v.bridge_left=static_cast<int16_t>(v.bridge_left+dx);v.bridge_right=static_cast<int16_t>(v.bridge_right-dx);};
        if(v.bridge_left!=8 && (p.joystick&4) && !collision(assets,level,word(v.x)-4,word(v.y)+64))move(-4);
        if(v.bridge_right!=8 && (p.joystick&8) && !collision(assets,level,word(v.x)+32,word(v.y)+64))move(4);
        build_vehicle_bridge(v,assets,level,parts);
        if(p.fire_edge){v.handler=0x74ca0;v.bridge_left&=~15;v.bridge_right&=~15;v.vy=0;}
        break;
    }
    default:break;
    }
}
}
