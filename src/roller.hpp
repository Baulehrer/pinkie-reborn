#pragma once
#include "player.hpp"
namespace pinkie {
struct Roller {
    int x=0,y=0,left=0,right=0,phase=0,wait=0;
    bool rightward=false;
    uint32_t frame=0x709a6;
};
inline Roller spawn_roller(const ObjectRecord& record){
    Roller roller;
    roller.x=record.px;roller.y=record.py;
    if(!record.payload.empty())roller.rightward=record.payload[0]!=0;
    if(record.payload.size()>1)roller.left=record.payload[1]*16+64;
    if(record.payload.size()>2)roller.right=record.payload[2]*16+64;
    return roller;
}
inline bool step_roller(Roller& roller,const Assets& assets,const Level& level,uint32_t tick,bool visible,Player& player){
    auto tile=[&](int dx,int dy){
        const int column=(roller.x+dx-64)>>4,row=(roller.y+dy)>>4;
        return column>=0 && row>=0 && column<level.w && row<level.h?level.ids[row*level.w+column]:uint8_t(0);
    };
    if(roller.wait){
        if(!--roller.wait)return false;
        roller.frame=(tick&2)?0x70990:0x709a6;
    }else{
        ++roller.phase;
        constexpr int left_moves[]={0,0,-9,-9,-7,-5,-2};
        constexpr int right_moves[]={0,2,5,7,9,9,0};
        if(roller.phase<=6){
            roller.x=static_cast<int16_t>(roller.x+(roller.rightward?right_moves[roller.phase]:left_moves[roller.phase]));
            roller.frame=roller.rightward?(roller.phase==6?0x709a6:0x709a6+22*roller.phase):0x70a14-22*(roller.phase-1);
            if(roller.phase==1 && visible)player.sound_event=0x84;
        }
        if(roller.phase==10){
            roller.phase=0;
            if(!roller.rightward && roller.x<roller.left)roller.rightward=true;
            else if(roller.rightward && roller.x>roller.right)roller.rightward=false;
            if(assets.collision_flags(tile(roller.rightward?32:-20,0)))roller.rightward=!roller.rightward;
            if(tile(8,-8)==51)roller.wait=200;
        }
    }
    return true;
}
inline bool roller_contact(const Roller& roller,Player& player,bool visible){
    if(!visible || player.mode!=PlayerMode::Normal ||
       uint16_t((player.x>>16)+20-roller.x)>=32 ||
       uint16_t(roller.y-(player.y>>16))>=32)return false;
    if((roller.phase==0 || roller.phase>7) && (player.vy>>16)>3){
        player.sound_event=0x7e;
        player.forced_jump_ticks=30;
        player.jump_ticks=1;
        return false;
    }
    return true;
}

}
