#include "shop_actors.hpp"
namespace pinkie {
namespace {
void word(int32_t& value,int high){value=static_cast<int32_t>((uint32_t(uint16_t(high))<<16)|(uint32_t(value)&65535));}
}
void ShopActors::reset(){
    *this={};
    constexpr int heights[]={0,24,40,56,72,88,104,120,136,152,160};
    for(unsigned i=0;i<11;++i){
        auto& actor=slots[34-i];actor.frame=i?0x6eeec:0x6eed6;actor.handler=0x6d006;
        actor.x=480*65536;actor.y=heights[i]*65536;actor.flags=0x80000000;++count;
    }
}
bool ShopActors::purchase(int column,int row){
    for(auto& actor:slots)if(actor.frame==0x6eca6){
        actor.frame=0x6ee94;actor.handler=0x6cfc8;
        word(actor.x,column*16+64);word(actor.y,row*16+48);actor.flags|=0x80000000;++count;return true;
    }
    return false;
}
void ShopActors::step(bool animate){
    for(auto& actor:slots){
        switch(actor.handler){
        case 0x6cfc8:
            actor.frame+=22;if(actor.frame==0x6eec0)actor.handler=0x6cfe6;
            break;
        case 0x6cfe6:
            word(actor.y,(actor.y>>16)+4);
            if(static_cast<int16_t>(uint32_t(actor.y)>>16)==152){actor.handler=0x6d008;--low_word;}
            break;
        case 0x6d008:
            word(actor.y,static_cast<int16_t>(uint32_t(actor.y)>>16)^1);
            word(actor.x,(actor.x>>16)+4);
            if(static_cast<int16_t>(uint32_t(actor.x)>>16)>480){actor={};--count;}
            break;
        default:break;
        }
    }
    if(animate)++animation_tick;
}
uint8_t ShopActors::graphic(uint8_t tile) const {
    return tile>=193 && tile<=196?193+(tile-193+(animation_tick&3))%4:tile;
}
}
