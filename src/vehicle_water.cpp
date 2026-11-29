#include "vehicle_water.hpp"
namespace pinkie {
namespace {
int word(int32_t v){return static_cast<int16_t>(uint32_t(v)>>16);}
void set_word(int32_t& v,int w){v=static_cast<int32_t>((uint32_t(uint16_t(w))<<16)|(uint32_t(v)&65535));}
int tile(const Assets& assets,const Level& level,int x,int y){
    const int col=(uint16_t(x)>>4)-4,row=uint16_t(y)>>4;
    if(col<0 || col>=level.w || row>=level.h)return 0;
    return assets.tile_class(level.ids[row*level.w+col]);
}
}
void enter_vehicle_water(Vehicle& v,Player& p,const Assets& assets,const Level& level){
    if((v.flags&0x40000000) || v.vy<0)return;
    if(!(v.upgrades&128)){
        if(!(v.flags&4) && tile(assets,level,word(v.x)+16,word(v.y)+24)==13){
            v.handler=0x742b4;
            if(p.mode==PlayerMode::Vehicle)exit_vehicle(v,p);
            set_word(v.vy,0);
        }
        return;
    }
    if(!(v.flags&0x10000000) && tile(assets,level,word(v.x)+16,word(v.y)+48)==13){
        v.flags|=0x10000000;v.water_anim_index=v.water_anim_delay=0;return;
    }
    if(tile(assets,level,word(v.x)+16,word(v.y))!=13)return;
    v.handler=0x742be;p.sound_event=0x120;v.flags|=4;v.vx=0;set_word(v.vy,2);
    if(p.mode==PlayerMode::Vehicle)p.flags|=4;
}
bool animate_vehicle_water(Vehicle& v,Player& p){
    bool folded=false;
    auto animate=[&](const uint32_t* frames,int count,int delay){
        const int index=v.water_anim_index/4;
        if(index<0 || index>=count){v.water_anim_index=0;return;}
        v.wheel_frame=frames[index];
        if(v.water_anim_delay)--v.water_anim_delay;
        else {v.water_anim_delay=delay;v.water_anim_index=static_cast<uint16_t>(v.water_anim_index+4);if(index+1==count)v.water_anim_index=0;}
    };
    const bool direction=v.flags&1;
    constexpr uint32_t unfold[]={0x6f7b0,0x6f7b0,0x6f7c6,0x6f7dc,0x6f9d6,0x6f9c0,0x6f9aa,0x701be};
    constexpr uint32_t fold[]={0x6f9aa,0x6f9aa,0x6f9c0,0x6f9d6,0x6f7dc,0x6f7c6,0x6f7b0,0x701be};
    auto change=[&](const uint32_t* table){
        animate(table,8,2);
        if(direction && v.wheel_frame>=0x6f9aa && v.wheel_frame<=0x6f9d6)v.wheel_frame+=66;
    };
    if(v.flags&0x10000000){
        change(unfold);
        if(v.wheel_frame!=0x701be)return false;
        v.water_anim_index=v.water_anim_delay=0;v.flags&=~0x10000000u;
    }
    if(v.flags&0x08000000){
        change(fold);
        if(v.wheel_frame!=0x701be)return false;
        v.water_anim_index=v.water_anim_delay=0;v.flags&=~0x08000000u;
        // 0x73e48 calls base pose once more after folding completes.
        folded=true;
    }
    if(!(v.flags&4))return folded;
    constexpr uint32_t propeller[]={0x6f8a2,0x6f8b8,0x6f8ce,0x6f8e4,0x6f8fa,0x6f910};
    animate(propeller,6,word(v.idle_phase));
    if(direction)v.wheel_frame+=132;
    if(v.wheel_visible && !v.water_anim_delay && (v.water_anim_index==12 || !v.water_anim_index))p.sound_event=0x4e;
    return false;
}
}
