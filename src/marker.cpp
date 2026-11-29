#include "marker.hpp"
namespace pinkie {
namespace {
void stamp(Marker& marker,Level& level,int section,bool restore){
    const int values[4]={restore?194:198,restore?195:199,restore?214:218,restore?215:219};
    if(marker.cell>=level.ids.size())return;
    if(section==3){
        const size_t offsets[]={0,1,size_t(level.w),size_t(level.w)+1};
        for(int i=0;i<4;++i)if(marker.cell+offsets[i]<level.ids.size())level.ids[marker.cell+offsets[i]]=values[i];
    }else{
        level.ids[marker.cell]=restore?100:0;
        if(marker.cell+level.w<level.ids.size())level.ids[marker.cell+level.w]=restore?120:0;
    }
}
void accelerate(int32_t& velocity,int32_t& position,int amount,int terminal){
    velocity=(velocity>>16)==terminal ? terminal*kOne : static_cast<int32_t>(uint32_t(velocity)+uint32_t(amount));
    position=static_cast<int32_t>(uint32_t(position)+uint32_t(velocity));
}
}
void initialize_marker(Marker& marker,const ObjectRecord& record){
    marker={};marker.source=record;marker.countdown=record.payload.empty()?0:uint16_t(record.payload[0]*25);
}
bool marker_due(Marker& marker,const ObjectRecord& record,Camera camera){
    if(marker.phase || !marker.countdown)return false;
    if(uint16_t(record.px-64-camera.hs)>=320 || uint16_t(record.py-camera.vs)>=192)return false;
    return --marker.countdown==0;
}
void spawn_marker(Marker& marker,const ObjectRecord& record,Level& level,int section){
    marker.phase=1;marker.x=(record.px+(section==3?1:0))*kOne;
    marker.y=(record.py+(section==3?2:-16))*kOne;
    marker.vx=0;marker.vy=section==3?0:-6*kOne;marker.timer=section==3?255:125;
    marker.frame=section==3?0x6ee68:0x7073e;
    const int column=((marker.x>>16)+(section==3?0:8)-64)>>4;
    const int row=((marker.y>>16)+(section==3?0:8))>>4;
    marker.cell=(row>=0 && column>=0 && column<level.w)?size_t(row)*level.w+column:level.ids.size();
    stamp(marker,level,section,false);
}
bool update_marker(Marker& marker,Player& player,Level& level,uint32_t tick,int section){
    if(marker.phase==1){
        marker.frame=(section==3?0x6ee68:0x7073e)+((tick&2)?22:0);
        if(!--marker.timer){player.sound_event=0xd2;marker.phase=2;marker.frame=section==3?0x6ee68:0x7073e;return false;}
        if(!(player.flags&0x40000000) && (uint32_t(player.vy)>>24)==0 &&
           uint16_t((marker.x>>16)+8-(player.x>>16))<24 &&
           uint16_t((marker.y>>16)-(player.y>>16))<32){
            player.vy=static_cast<int32_t>((uint32_t(player.vy)&65535)|(uint32_t(uint16_t(-6))<<16));
            player.sound_event=0x7e;stamp(marker,level,section,true);marker.countdown=250;marker.phase=0;marker.frame=0;
        }
    }else if(marker.phase==2){
        if(marker.vy){marker.y=static_cast<int32_t>(uint32_t(marker.y)+uint32_t(marker.vy));marker.vy=static_cast<int32_t>(uint32_t(marker.vy)+0x4000);}
        else{marker.phase=3;marker.timer=250;if(section!=3)marker.x-=8*kOne;}
    }
    if(marker.phase==3){
        if(!--marker.timer){marker.phase=4;marker.frame=0x700f8;return false;}
        marker.frame=section==3?0x6ee68+((tick&4)?22:0):0x7076a+((marker.flags&1)?44:0)+((tick&1)?22:0);
        const int direction=(marker.flags&1)?1:-1;
        marker.vx=static_cast<int32_t>(uint32_t(marker.vx)+uint32_t(direction*0x2000));
        int32_t speed=direction<0?static_cast<int32_t>(0u-uint32_t(marker.vx)):marker.vx;
        if((speed>>16)==4 || (speed>>16)==5)speed=4*kOne;
        marker.vx=direction<0?static_cast<int32_t>(0u-uint32_t(speed)):speed;
        marker.x=static_cast<int32_t>(uint32_t(marker.x)+uint32_t(marker.vx));
        accelerate(marker.vy,marker.y,(marker.flags&16)?0x4000:-0x4000,(marker.flags&16)?4:-4);
        marker.flags&=~17u;
        if(marker.x<player.x)marker.flags|=1;
        if(marker.y<player.y)marker.flags|=16;
        return true;
    }else if(marker.phase==4 && !(tick&1)){
        marker.frame+=22;if(marker.frame==0x70150){marker.phase=0;marker.frame=0;}
    }
    return false;
}
}
