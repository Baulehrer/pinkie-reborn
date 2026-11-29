#include "crusher.hpp"
namespace pinkie {
namespace {
int word(int32_t v){return static_cast<int16_t>(static_cast<uint32_t>(v)>>16);}
int32_t add(int32_t a,int32_t b){return static_cast<int32_t>(static_cast<uint32_t>(a)+static_cast<uint32_t>(b));}
int32_t low_sub(int32_t a,int b){return static_cast<int32_t>((static_cast<uint32_t>(a)&0xffff0000u)|static_cast<uint16_t>(a-b));}
void word_add(int32_t& a,int b){a=static_cast<int32_t>((static_cast<uint32_t>(static_cast<uint16_t>(word(a)+b))<<16)|(static_cast<uint32_t>(a)&65535));}
bool negative_byte(int32_t a){return (static_cast<uint32_t>(a)>>24)!=0;}
}
int crusher_width(const Crusher& a){return a.variant==2 ? 64 : 96;}
int crusher_height(const Crusher& a){return a.variant==0 ? 96 : 64;}
std::vector<CrusherPart> crusher_part_layout(uint8_t variant){
    if(variant==0)return {{0x70308,0,32},{0x7031e,0,64},{0x70334,32,0},{0x7034a,32,32},{0x70360,32,64},{0x70376,64,0},{0x7038c,64,32},{0x703a2,64,64}};
    if(variant==1)return {{0x7031e,0,32},{0x70334,32,0},{0x70360,32,32},{0x70376,64,0},{0x703a2,64,32}};
    return {{0x7031e,0,32},{0x70376,32,0},{0x703a2,32,32}};
}
Crusher spawn_crusher(const ObjectRecord& r){
    Crusher a;a.flags=0x80000000;a.x=r.px*kOne;a.y=r.py*kOne;
    auto byte=[&](size_t n){return n<r.payload.size() ? r.payload[n] : uint8_t{0};};
    a.variant=byte(0);const int speed=static_cast<int8_t>(byte(1))*8192;
    if(r.type==7){a.handler=0x7a600;a.vy=speed;a.flags|=speed<0 ? 0 : 0x10;a.top=static_cast<int16_t>(byte(2)*16);a.bottom=static_cast<int16_t>(byte(3)*16+64);}
    else {a.vx=speed;a.flags|=speed<0 ? 0 : 1;a.left=static_cast<int16_t>(byte(2)*16+64);a.right=static_cast<int16_t>(byte(3)*16+64);}
    return a;
}
bool step_crusher(Crusher& a,Player& p,int hs,int vs,size_t free_slots){
    const bool vertical=a.handler==0x7a600;auto& v=vertical ? a.vy : a.vx;auto& pos=vertical ? a.y : a.x;
    const int lo=vertical ? a.top : a.left,hi=vertical ? a.bottom : a.right;
    const int32_t previous=v;
    if(negative_byte(v) ? word(pos)<lo : word(pos)>hi)v=static_cast<int32_t>(0u-static_cast<uint32_t>(v));
    pos=add(pos,v);
    const int width=crusher_width(a),height=crusher_height(a);
    const bool nearby=(a.flags&0x80000000) ||
        (low_sub(static_cast<uint16_t>(word(a.x))+width-64,hs)<=320+width &&
         low_sub(static_cast<uint16_t>(word(a.y))+height,vs)<=192+height);
    bool crush=false;
    if(nearby){
        crush=!p.invulnerable && low_sub(static_cast<uint16_t>(word(a.x))+width-8,word(p.x))<=width+16 &&
              low_sub(static_cast<uint16_t>(word(a.y))+height-8,word(p.y))<=height+16;
        if(!(a.flags&0x10000)){
            a.flags|=0x10000;
            for(const auto& part:crusher_part_layout(a.variant)){if(a.parts.size()>=free_slots)break;a.parts.push_back(part);}
        }
    } else {a.flags&=~0x10000u;a.parts.clear();}
    if((a.flags&0x10000) && previous!=v)p.sound_event=0x9c;
    return crush;
}
void step_hazard_particle(HazardParticle& a,const Assets& assets,const Level& level){
    if(!a.active)return;
    const int col=(word(a.x)+2-kMapOriginX)>>4,row=(word(a.y)+2)>>4;
    if(col>=0 && row>=0 && col<level.w && row<level.h){
        const auto id=level.ids[static_cast<size_t>(row)*level.w+col];
        if(assets.tile_class(id)==13 || assets.collision_flags(id)){a={};a.timer=0;a.active=false;return;}
    }
    word_add(a.x,(word(a.y)&4) ? -1 : 1);word_add(a.y,-2);
    if(a.timer && --a.timer==0){a={};a.timer=0;a.active=false;}
}
}
