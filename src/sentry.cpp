#include "sentry.hpp"
namespace pinkie {
namespace {
int word(int32_t n){return static_cast<int16_t>(uint32_t(n)>>16);}
void set_word(int32_t& n,int value){n=static_cast<int32_t>((uint32_t(uint16_t(value))<<16)|(uint32_t(n)&65535));}
struct Cell {int kind=0,flags=0;};
Cell cell(const Assets& a,const Level& l,int x,int y){
    const int col=(uint16_t(x)>>4)-4,row=uint16_t(y)>>4;
    if(col<0 || col>=l.w || row>=l.h)return {};
    const auto id=l.ids[row*l.w+col];return {a.tile_class(id),a.collision_flags(id)};
}
template<size_t N>void animate(Sentry& a,const uint32_t (&frames)[N],uint16_t delay){
    a.frame=frames[a.index/4];
    if(a.delay)--a.delay;else{a.delay=delay;a.index+=4;if(a.index==N*4)a.index=0;}
}
}
SentryResult step_sentry(Sentry& a,Player& p,const Assets& assets,const Level& level,uint32_t tick,bool visible,int section,uint16_t gate){
    SentryResult result;
    if(a.attacking){
        constexpr uint32_t left[]={0x70af0,0x70af0,0x70b06,0x70b06,0x70b06,0x70b06,0x70b8a,0x70b8a,0x70b8a,0x70b8a,0x70b06,0x70b06,0x70af0};
        constexpr uint32_t right[]={0x70b5e,0x70b5e,0x70b74,0x70b74,0x70b74,0x70b74,0x70ba0,0x70ba0,0x70ba0,0x70ba0,0x70b74,0x70b74,0x70b5e};
        if(a.vx<0)animate(a,left,1);else animate(a,right,1);
        if(a.index==48){a.attacking=false;a.index=a.delay=0;}
        if(!a.delay && a.index==28){
            p.sound_event=0xae;WalkerShot shot;shot.frame=0x708ca;shot.handler=0x7921c;
            shot.x=(word(a.x)+18-(a.vx<0?34:0))*kOne;shot.y=(word(a.y)-6)*kOne;shot.vx=a.vx*4;shot.vy=0;result.shot=shot;
        }
    }else{
        if(word(a.vy)!=8)set_word(a.vy,word(a.vy)+1);
        a.y=static_cast<int32_t>(uint32_t(a.y)+uint32_t(a.vy));++a.fall_ticks;
        if(cell(assets,level,word(a.x)+16,word(a.y)+16).flags){
            set_word(a.y,word(a.y)&~15);set_word(a.vy,0);a.fall_ticks=0;
            bool walk=true;
            if(a.backoff){
                a.x=static_cast<int32_t>(uint32_t(a.x)-uint32_t(a.vx));
                if(!--a.backoff){a.attacking=true;a.index=a.delay=0;walk=false;}
            }else{
                if(section==3 && visible && uint16_t(word(a.y)-16-word(p.y))<8)a.vx=word(a.x)<word(p.x)?kOne:-kOne;
                a.x=static_cast<int32_t>(uint32_t(a.x)+uint32_t(a.vx));
            }
            if(walk){
                const int x=word(a.x)+(a.vx<0?0:32),y=word(a.y)+7;
                const auto side=cell(assets,level,x,y);
                if(side.flags){if(side.kind==81)a.backoff=25;else a.vx=-a.vx;}
                else if(cell(assets,level,x,(uint16_t(y)&~15)-16).flags)a.vx=-a.vx;
                else{
                    constexpr uint32_t left[]={0x70aae,0x70ac4,0x70ada,0x70ac4};
                    constexpr uint32_t right[]={0x70b1c,0x70b32,0x70b48,0x70b32};
                    if(a.vx<0)animate(a,left,2);else animate(a,right,2);
                }
            }
        }
    }
    result.damage=visible && contact(p,word(a.x),word(a.y),tick,gate);
    if(a.frame<0x70bb6 && section==3)a.frame+=0x108;
    return result;
}
}
