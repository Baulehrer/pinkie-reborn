#include "checkpoint.hpp"
namespace pinkie {
namespace {
int32_t set_word(int32_t value,int word) {return static_cast<int32_t>((uint32_t(value)&65535)|(uint32_t(uint16_t(word))<<16));}
}
void Checkpoint::capture(const Player& p,const Vehicle& v,int16_t current_level) {
    if(captured || p.frame_address==0x6eca6)return;
    captured=true;x=static_cast<int16_t>(v.x>>16);y=static_cast<int16_t>(v.y>>16);level=current_level;handler=v.handler;
}
bool Checkpoint::restore(Vehicle& v,int16_t current_level) const {
    if(!captured || (!x && !y) || current_level!=level)return false;
    v.x=set_word(v.x,x);v.y=set_word(v.y,y);v.handler=0x73fec;v.active=true;v.bounce=0;v.charge=0;v.bounce_index=-1;v.checkpoint_has_x=x!=0;return true;
}
bool consume_life(int& lives) {lives=static_cast<int16_t>(lives-1);return lives==-1;}
}
