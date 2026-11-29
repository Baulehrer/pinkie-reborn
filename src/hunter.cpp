#include "hunter.hpp"
namespace pinkie {
HunterResult step_hunter(Hunter& a,Player& p,const Assets& assets,const Level& level,uint32_t tick,bool visible,uint16_t gate){
    HunterResult result;
    auto probe=[&](int dx,int dy){
        const int col=((a.x>>16)+dx-64)>>4,row=((a.y>>16)+dy)>>4;
        return col>=0 && row>=0 && col<level.w && row<level.h?row*level.w+col:-1;
    };
    auto hit= [&](){return visible && contact(p,a.x>>16,a.y>>16,tick,gate);};
    if(a.phase==4){
        if(!(tick&1)){a.frame+=22;if(a.frame==0x70150)a.active=false;}
        return result;
    }
    if(a.phase==3){
        if(!--a.timer){a.phase=0;p.sound_event=0xf6;}
        return result;
    }
    if(a.phase==2){
        result.damage=hit();
        if(!--a.timer){
            a.phase=3;a.timer=6;
            if(a.config&2){
                WalkerShot shot;shot.x=((a.x>>16)+2)*kOne;shot.y=((a.y>>16)-2)*kOne;
                shot.vx=(a.rightward?3:-3)*kOne;shot.vy=-8*kOne;
                shot.flags|=0x30000;shot.bounce=-8;shot.timer=80;result.shot=shot;
            }
        }else{
            a.frame+=22;if(a.frame==0x706e6)a.frame=0x70662;
            if(a.timer<6)a.frame=0x706d0;
        }
        return result;
    }
    if(hit()){
        if(!(p.flags&0x40000000) && (uint32_t(p.vy)>>24)==0){
            const int cell=probe(16,40);
            if(cell>=0 && assets.tile_class(level.ids[cell])==81)result.blast_cell=cell;
            p.vy=static_cast<int32_t>((uint32_t(p.vy)&65535)|(uint32_t(uint16_t(-5))<<16));
            a.phase=4;a.frame=0x700f8;a.x+=8*kOne;a.y+=8*kOne;
            return result;
        }
        result.damage=true;
    }
    a.frame=a.rightward?0x706ba:0x70662;
    if(a.config&1){
        if(visible)a.visibility_grace=75;
        else if(a.visibility_grace)--a.visibility_grace;
        else return result;
    }
    const int direction=a.rightward?1:-1;
    a.vx=static_cast<int32_t>(uint32_t(a.vx)+uint32_t(direction*kOne));
    int32_t speed=direction<0?static_cast<int32_t>(0u-uint32_t(a.vx)):a.vx;
    if((speed>>16)==8 || (speed>>16)==9)speed=8*kOne;
    a.vx=direction<0?static_cast<int32_t>(0u-uint32_t(speed)):speed;
    a.x=static_cast<int32_t>(uint32_t(a.x)+uint32_t(a.vx));
    if(a.vx<0 && (a.x>>16)<a.left)a.rightward=true;
    else if(a.vx>=0 && (a.x>>16)>a.right)a.rightward=false;
    const int cell=probe(a.vx<0?0:31,20);
    if(cell>=0 && assets.collision_flags(level.ids[cell])==1){
        a.vx=static_cast<int32_t>(0u-uint32_t(a.vx));a.rightward=!a.rightward;
        if(assets.tile_class(level.ids[cell])==81)result.blast_cell=cell;
    }
    if(a.config&1){
        if(!a.vx){p.sound_event=0xfc;a.phase=2;a.timer=25;}
        else if(visible && !(tick&15))a.rightward=a.x<p.x;
    }
    return result;
}
}
