#include "roamer.hpp"
namespace pinkie {
namespace {
int word(int32_t n){return static_cast<int16_t>(static_cast<uint32_t>(n)>>16);}
int32_t add(int32_t a,int32_t b){return static_cast<int32_t>(static_cast<uint32_t>(a)+static_cast<uint32_t>(b));}
void set_word(int32_t& n,int v){n=static_cast<int32_t>((static_cast<uint32_t>(static_cast<uint16_t>(v))<<16)|(static_cast<uint32_t>(n)&65535));}
bool within(int n,unsigned size){return static_cast<uint16_t>(n)<size;}
uint8_t tile(const Assets& assets,const Level& level,int x,int y){
    const int col=(static_cast<uint16_t>(x)>>4)-4,row=static_cast<uint16_t>(y)>>4;
    if(col<0 || col>=level.w || row>=level.h)return 0;
    return assets.tile_class(level.ids[static_cast<size_t>(row)*level.w+col]);
}
uint8_t marker(const Roamer& a,const Level& level){
    const int col=(static_cast<uint16_t>(word(a.x)+15)>>4)-4,row=static_cast<uint16_t>(word(a.y)-8)>>4;
    const int index=row*120+col;
    for(const auto& entry:level.lst)if(entry.first==index)return entry.second;
    return 0;
}
void slope(Roamer& a,const Assets& assets,const Level& level){
    a.slope_vx=a.slope_vy=0;a.flags&=~0x20000000u;
    if(static_cast<uint32_t>(a.vy)>>24)return;
    const int x=word(a.x),row=(static_cast<uint16_t>(word(a.y)+20)>>4);
    for(int r:{row,row-1}){
        const auto* profile=assets.slope(tile(assets,level,x+16,r*16));
        if(!profile)continue;
        const int h=profile->height[static_cast<uint16_t>(x)&15];if(h==255)continue;
        a.slope_vx=profile->vx;a.slope_vy=profile->vy;
        const int surface=r*16+h+16;
        if(within(word(a.y)+35-surface,18)){set_word(a.y,surface-32);a.vy=kOne;a.flags|=0x60000000;}
    }
}
void move(Roamer& a,int terminal){
    const bool right=a.flags&1;
    a.vx=add(a.vx,right ? (terminal==3 ? 0x8000 : kOne) : -(terminal==3 ? 0x8000 : kOne));
    // Caller accelerations are 0x8000 for limit 3 and 0x10000 for limit 5.
    int32_t v=right ? a.vx : static_cast<int32_t>(0u-static_cast<uint32_t>(a.vx));
    if(word(v)==terminal || word(v)==terminal+1)v=terminal*kOne;
    a.vx=right ? v : static_cast<int32_t>(0u-static_cast<uint32_t>(v));a.x=add(a.x,a.vx);
}
void friction(Roamer& a){
    if(a.vx<0){a.vx=add(a.vx,0x8000);if(a.vx>0)a.vx=0;}
    else if(a.vx>0){a.vx=add(a.vx,-0x8000);if(a.vx<0)a.vx=0;}
    a.x=add(a.x,a.vx);
}
bool watching(const Roamer& a,const Player& p){
    return within(word(a.y)+16-word(p.y),64) && within(word(p.x)+100-word(a.x),200) &&
           (word(p.x)<word(a.x) ? bool(p.flags&1) : !(p.flags&1));
}
void marker_direction(Roamer& a,uint8_t m,bool stop){
    if(m==56){a.flags&=~1u;if(stop)a.vx=0;}
    if(m==57){a.flags|=1;if(stop)a.vx=0;}
}
void frame(Roamer& a,const Level& level){
    if(a.vx){
        a.idle=0;a.frame=(a.flags&1 ? 0x70242 : 0x701ea)+static_cast<uint16_t>(a.index)/4*22;
        if(a.delay)a.delay=static_cast<int16_t>(a.delay-1);
        else {a.delay=1;a.index=static_cast<int16_t>((a.index+4)%8);}
    } else {
        if(marker(a,level)){
            a.idle=static_cast<int16_t>(a.idle+1);
            if(a.idle==10)a.frame=(a.flags&1) ? 0x7026e : 0x70216;
            else if(a.idle==13)a.frame=(a.flags&1) ? 0x70284 : 0x7022c;
            else if(a.idle==1)a.frame=(a.flags&1) ? 0x70242 : 0x701ea;
        } else a.frame=(a.flags&1) ? 0x70242 : 0x701ea;
    }
}
}
Roamer spawn_roamer(const ObjectRecord& record,OriginalRandom& random){
    Roamer a;a.x=record.px*kOne;a.y=record.py*kOne;a.flags=(!record.payload.empty() && record.payload[0]) ? 1 : 0;
    a.phase=random.next();return a;
}
bool step_roamer(Roamer& a,const Player& p,const Assets& assets,const Level& level,uint32_t tick,uint16_t gate){
    if(a.handler==0x7a842){
        if(watching(a,p))a.handler=0x7a958;
        else {
            slope(a,assets,level);++a.phase;
            if(a.phase&64)move(a,3);else friction(a);
            marker_direction(a,marker(a,level),false);
            if(a.facing_delay || a.phase){--a.facing_delay;if(!a.facing_delay){a.flags|=1;if(word(p.x)<word(a.x))a.flags&=~1u;}}
        }
    } else {
        slope(a,assets,level);
        if(watching(a,p)){
            if(word(p.x)<word(a.x))a.flags|=1;else a.flags&=~1u;
            const auto m=marker(a,level);
            if(m==56 || m==57)marker_direction(a,m,true);else move(a,5);
        } else {
            friction(a);marker_direction(a,marker(a,level),true);
            if(!a.vx){a.handler=0x7a842;a.facing_delay=12;}
        }
    }
    frame(a,level);
    return (a.flags&0x80000000) && contact(p,word(a.x),word(a.y),tick,gate);
}
}
