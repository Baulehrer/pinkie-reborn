#include "shocker.hpp"
#include <algorithm>
namespace pinkie {
ShockerResult step_shocker(Shocker& a,Player& p,const Assets& assets,const Level& level,uint32_t tick,bool visible,uint16_t gate){
    ShockerResult result;
    if(visible && (a.config&2)){
        a.frame=0x7094e;
        if((tick&255)<50){
            if(!(tick&3))p.sound_event=0xa8;
            if(tick&1)a.frame=0x70964;
        }
        if((tick&255)==51){
            p.sound_event=0xae;
            for(int direction:{-1,1}){
                WalkerShot shot;shot.frame=0x7097a;shot.handler=0x7923c;
                shot.x=((a.x>>16)+8)*kOne;shot.y=((a.y>>16)+8)*kOne;
                shot.vx=(tick&256)?direction*4*kOne:0;shot.vy=(tick&256)?0:direction*4*kOne;
                result.shots.push_back(shot);
            }
        }
    }
    const int px=(a.x>>16)+(a.vertical?15:(a.velocity<0?0:32));
    const int py=(a.y>>16)+(a.vertical?(a.velocity<0?0:32):15);
    const int col=(px-64)>>4,row=py>>4;
    if(col>=0 && row>=0 && col<level.w && row<level.h){
        const int cell=row*level.w+col;
        if(assets.tile_class(level.ids[cell])==81)result.blast_cell=cell;
    }
    auto bounds=[&](){
        const int position=(a.vertical?a.y:a.x)>>16;
        if(a.velocity<0 && position<a.low)a.direction=true;
        else if(a.velocity>=0 && position>a.high)a.direction=false;
    };
    bounds();
    bool move=true;
    if(a.config&1){
        const int delta=a.vertical?((a.x>>16)+16-(p.x>>16)):((a.y>>16)+16-(p.y>>16));
        move=visible && uint16_t(delta)<32;
        if(move)a.direction=(a.vertical?a.y:a.x)<(a.vertical?p.y:p.x);
    }
    if(move){
        bounds();
        if(!(tick&32)){
            if(a.velocity<0)a.velocity=std::min(0,a.velocity+0x2000);
            else a.velocity=std::max(0,a.velocity-0x2000);
        }else{
            if(!(tick&31))p.sound_event=0xa2;
            const int direction=a.direction?1:-1;
            if(a.vertical){
                const int terminal=direction*2;
                a.velocity=(a.velocity>>16)==terminal?terminal*kOne:static_cast<int32_t>(uint32_t(a.velocity)+uint32_t(direction*0x1000));
            }else{
                a.velocity=static_cast<int32_t>(uint32_t(a.velocity)+uint32_t(direction*0x1000));
                int32_t speed=direction<0?static_cast<int32_t>(0u-uint32_t(a.velocity)):a.velocity;
                if((speed>>16)==2 || (speed>>16)==3)speed=2*kOne;
                a.velocity=direction<0?static_cast<int32_t>(0u-uint32_t(speed)):speed;
            }
        }
        auto& position=a.vertical?a.y:a.x;
        position=static_cast<int32_t>(uint32_t(position)+uint32_t(a.velocity));
    }
    if(visible && contact(p,a.x>>16,a.y>>16,tick,gate))request_player_crush(p);
    return result;
}
}
