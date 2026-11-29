#include "vehicle_weapon.hpp"
#include "walker.hpp"
namespace pinkie {
namespace {
constexpr uint8_t sequence[]={0,0,1,1,2,2,3,3,4,4,5,5,6,8,10,9,8,7,6,5,5,4,4,3,3,2,2,1,1,0,0,255};
constexpr uint32_t hidden=0x6eca6;
constexpr uint32_t frames[11][4]={
 {0x6fa2e,hidden,hidden,hidden},{0x6fa44,hidden,hidden,hidden},{0x6fa5a,hidden,hidden,hidden},
 {0x6fa70,hidden,hidden,hidden},{0x6fa86,hidden,hidden,hidden},{0x6fa9c,hidden,hidden,hidden},
 {0x6fab2,0x6fade,hidden,hidden},{0x6fab2,0x6fac8,0x6fade,hidden},
 {0x6fab2,0x6fac8,0x6fade,hidden},{0x6fab2,0x6fac8,0x6fac8,0x6fade},
 {0x6fab2,0x6fac8,0x6fac8,0x6fade}};
constexpr int16_t offsets[11][8]={
 {1,33,0,0,0,0,0,0},{1,33,0,0,0,0,0,0},{1,33,0,0,0,0,0,0},
 {1,33,0,0,0,0,0,0},{1,33,0,0,0,0,0,0},{1,33,0,0,0,0,0,0},
 {2,33,-14,33,0,0,0,0},{2,33,-14,37,-22,33,0,0},
 {2,33,-14,37,-30,33,0,0},{2,33,-14,37,-30,37,-38,33},
 {2,33,-14,37,-30,37,-46,33}};
}
void trigger_vehicle_weapon(Vehicle& v,Player& p,uint16_t control,bool fire_edge) {
    if(!(v.upgrades&2) || !fire_edge || (control&3) || v.flap_handler!=0x6e2ea)return;
    p.sound_event=0x36;v.flap_handler=0x7534a;v.weapon_index=0;
}
void step_vehicle_weapon(Vehicle& v,Player& p,const Assets& assets,Level& level) {
    if(v.flap_handler!=0x7534a)return;
    v.flap_frame=hidden;for(auto& part:v.weapon_parts)part.frame=hidden;
    if(v.weapon_index>=31){v.flap_handler=0x6e2ea;return;}
    const unsigned phase=sequence[v.weapon_index++];
    for(unsigned i=0;i<4;++i) {
        uint32_t frame=frames[phase][i];const int dx=offsets[phase][i*2],dy=offsets[phase][i*2+1];
        int x=static_cast<int16_t>((v.x>>16)+dx-5);
        const int y=static_cast<int16_t>((v.y>>16)+dy+v.pose_bounce-9);
        if((v.flags&1) && frame!=hidden) {frame=frame - 0x6fa2e + 0x6faf4;x=static_cast<int16_t>(x-2*dx+22);}
        if(i==0){v.flap_frame=frame;v.flap_x=x;v.flap_y=y;}
        else v.weapon_parts[i-1]={frame,static_cast<int16_t>(x),static_cast<int16_t>(y)};
        if(v.weapon_index>=17)continue;
        int probe=0;
        if(frame==0x6fade || frame==0x6fa9c)probe=0;
        else if(frame==0x6fba4 || frame==0x6fb62)probe=15;
        else continue;
        const int column=(static_cast<uint16_t>(x+probe)>>4)-4,row=static_cast<uint16_t>(y+8)>>4;
        if(column<0 || column>=level.w || row>=level.h)continue;
        const int cell=row*level.w+column;const auto tile=level.ids[cell];
        if(!assets.collision_flags(tile))continue;
        if(assets.tile_class(tile)==81)start_block_explosion(level,p,cell);
        v.weapon_index=32-v.weapon_index;
    }
}
}
