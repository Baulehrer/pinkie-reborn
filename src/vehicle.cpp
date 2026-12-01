#include "vehicle.hpp"
#include "vehicle_weapon.hpp"
#include "vehicle_bridge.hpp"
#include "vehicle_water.hpp"
#include "movement.hpp"

namespace pinkie {
namespace {
constexpr uint32_t Ground=0x40000000, Slope=0x20000000;
int word(int32_t n) { return static_cast<int16_t>(static_cast<uint32_t>(n)>>16); }
void set_word(int32_t& n,int v) { n=static_cast<int32_t>((static_cast<uint32_t>(v)<<16)|(static_cast<uint32_t>(n)&65535)); }
int32_t add(int32_t a,int32_t b) { return static_cast<int32_t>(static_cast<uint32_t>(a)+static_cast<uint32_t>(b)); }
void friction(int32_t& v,int amount) {
    if(v<0) { v=add(v,amount);if(v>0)v=0; }
    else if(v>0) { v=add(v,-amount);if(v<0)v=0; }
}
struct Cell { int kind=0,flags=0,row=0; };
Cell cell(const Assets& a,const Level& l,int x,int y) {
    const int col=(static_cast<uint16_t>(x)>>4)-4,row=static_cast<uint16_t>(y)>>4;
    if(col<0||row<0||col>=l.w||row>=l.h)return {0,0,row};
    const auto id=l.ids[static_cast<size_t>(row)*l.w+col];
    return {a.tile_class(id),a.collision_flags(id),row};
}
void anchors(Vehicle& v) {
    v.anchor_x=word(v.x);v.anchor_y=static_cast<int16_t>(word(v.y)+47);
    v.target_x=word(v.x);v.target_y=static_cast<int16_t>(word(v.y)+30);
}
void vertical(Vehicle& v,Player& p,const Assets& a,const Level& l,bool water,bool damping=false) {
    if(!water && word(v.vy)==10)v.bounce_index=0;
    const int terminal=water ? 4 : 10,increment=water ? 0x4000 : 0x8000;
    if(damping)friction(v.vy,0x2000);
    else v.vy=word(v.vy)==terminal ? terminal*kOne : add(v.vy,increment);
    v.y=add(v.y,v.vy);
    int x=word(v.x),y=word(v.y);
    if(v.vy<0) {
        v.flags&=~Ground;
        if(y<=16 || cell(a,l,x,y+8).flags || cell(a,l,x+27,y+8).flags) {
            if(y>16)set_word(v.y,y&~15);
            set_word(v.y,word(v.y)+8);set_word(v.vy,1);
        }
        return;
    }
    v.slope_vx=v.slope_vy=0;v.flags&=~Slope;
    for(int offset:{0,-16}) {
        const auto c=cell(a,l,x+16,y+66+offset);
        const auto* profile=a.slope(c.kind);if(!profile)continue;
        const int height=profile->height[static_cast<uint16_t>(x)&15];if(height==255)continue;
        const int surface=c.row*16+height-32;
        v.slope_vx=profile->vx;v.slope_vy=profile->vy;
        if(static_cast<uint16_t>(word(v.y)+35-surface)<18) { set_word(v.y,surface-32);v.vy=kOne;v.flags|=Slope|Ground; }
    }
    if(v.flags&Slope)return;
    v.flags&=~Ground;
    const int left=(p.flags&4) ? 8 : 0,right=(p.flags&4) ? 19 : 27;
    if(cell(a,l,x+left,word(v.y)+63).flags || cell(a,l,x+right,word(v.y)+63).flags) {
        if(word(v.vy)>3)p.sound_event=0x90;
        set_word(v.y,word(v.y)&~15);v.vy=0;v.flags|=Ground;
    }
}
void wheels(Vehicle& v,uint16_t control=0x80) {
    const int direction=v.flags&1 ? 0x58 : 0;
    if(!v.vx) { v.wheel_frame=v.resting_wheel;return; }
    v.wheel_frame=0x6f700+v.wheel_index+direction;
    if(v.wheel_delay) --v.wheel_delay;
    else {
        v.wheel_delay=v.wheel_reload;
        // Input is disabled while Pinkie is on foot (0x741b0).
        if(!(control&12) && (static_cast<uint32_t>(v.vx)>>24&1)==(v.flags&1)) {
            v.wheel_index-=22;if(v.wheel_index==-22)v.wheel_index=66;
        } else { v.wheel_index+=22;if(v.wheel_index==88)v.wheel_index=0; }
    }
    v.resting_wheel=v.wheel_frame;
}
constexpr int bounce_table[]={0,3,5,5,4,3,2,1,0,1,2,2,1,0,-1};
}
void init_vehicle(Vehicle& v,const ObjectRecord& marker,uint8_t remaining_mask) {
    v={};v.active=true;v.flags=(!marker.payload.empty() && marker.payload[0]) ? 1 : 0;
    v.x=(marker.px+((v.flags&1) ? 4 : 9))*kOne;v.y=(marker.py-48)*kOne;
    v.resting_wheel=v.wheel_frame=0x6f700+((v.flags&1) ? 0x58 : 0);
    v.body_frame=(v.flags&1) ? 0x6f88c : 0x6f876;
    v.lower_frame=(v.flags&1) ? 0x6f808 : 0x6f7f2;
    v.remaining_mask=remaining_mask;anchors(v);
}
bool board_vehicle(Vehicle& v,Player& p) {
    if(!v.active || p.mode!=PlayerMode::Normal || (p.flags&0x40000008) ||
       (static_cast<uint32_t>(p.vy)>>24)!=0 || v.handler==0x742b4 ||
       static_cast<uint16_t>(word(p.x)+8-word(v.x))>=16 ||
       static_cast<uint16_t>(word(p.y)+8-word(v.y))>=16)return false;
    p.mode=PlayerMode::Vehicle;p.frame_address=0x6eca6;
    set_word(p.x,20000);set_word(p.y,20000);p.air_ticks=0;p.water_air=480;v.bounce_index=0;
    return true;
}
void exit_vehicle(const Vehicle& v,Player& p) {
    // Original helper 0x744a2 resets words/selected fields, preserving fractions,
    // global tick, immunity and the input-edge history during an ordinary exit.
    set_word(p.x,word(v.x));set_word(p.y,word(v.y)-8);p.walk_index=p.walk_timer=0;
    p.mode=PlayerMode::Normal;p.flags=(v.flags&1)|2;p.vx=0;set_word(p.vy,-10);
    p.grounded=false;p.facing_left=!(p.flags&1);
    p.frame_address=(p.flags&1) ? 0x6f062 : 0x6efde;p.sound_event=0xd8;
}
void select_shop_vehicle_pose(Vehicle& v,const Player& p,uint16_t control) {
    anchors(v);wheels(v,control);
    v.body_frame=(v.flags&1)?0x6f67c:0x6f666;
    if((v.flags&1)?(control&8):(control&4))v.body_frame=(v.flags&1)?0x6f6d4:0x6f692;
    if(p.frame_address!=0x6eca6)v.body_frame=(v.flags&1)?0x6f88c:0x6f876;
    v.lower_frame=(v.flags&1)?0x6f808:0x6f7f2;
}
void select_vehicle_charge_pose(Vehicle& v,uint32_t tick) {
    if(v.charge)v.body_frame=0x6f692+((tick&4)?22:0)+((v.flags&1)?44:0);
}
void charge_vehicle_jump(Vehicle& v,Player& p,uint16_t control) {
    if(!(v.upgrades&4))return;
    if(control&2) {
        v.bounce_index=-1;v.bounce=v.charge;
        if(!((p.physics_tick-1)&3) && v.charge!=8) {p.sound_event=0x5a;v.charge=static_cast<int16_t>(v.charge+1);}
    } else if(v.charge) {
        set_word(v.vy,static_cast<int16_t>(-2*v.charge));v.charge=0;v.bounce=0;v.slope_vx=0;p.sound_event=0x60;
    }
}
void step_vehicle_horizontal(Vehicle& v,Player& p,const Assets& a,const Level& l,uint16_t control) {
    (void)p;
    const auto params=movement_parameters(v.upgrades,v.section,v.flags&4);
    if(v.slope_vx && (v.upgrades&8))v.slope_vx=0;
    if(v.slope_vx) {
        v.vx=add(v.vx,v.slope_vx);
        const bool negative=(static_cast<uint32_t>(v.slope_vy)&0x8000)!=0;
        const int terminal=negative ? -v.slope_vy : v.slope_vy;
        int32_t normalized=negative ? static_cast<int32_t>(0u-static_cast<uint32_t>(v.vx)) : v.vx;
        if(word(normalized)==terminal || word(normalized)==terminal+1)normalized=terminal*kOne;
        v.vx=negative ? static_cast<int32_t>(0u-static_cast<uint32_t>(normalized)) : normalized;
    }
    if(control&12) {
        if(v.wheel_reload)--v.wheel_reload;
        v.idle_phase=0;
        const int direction=(control&4) ? -1 : 1;
        if(direction<0)v.flags&=~1u;else v.flags|=1;
        v.vx=add(v.vx,direction*params.vehicle_accel);
        int32_t speed=direction<0 ? static_cast<int32_t>(0u-static_cast<uint32_t>(v.vx)) : v.vx;
        if(word(speed)==params.vehicle_limit || word(speed)==params.vehicle_limit+1)speed=params.vehicle_limit*kOne;
        v.vx=direction<0 ? static_cast<int32_t>(0u-static_cast<uint32_t>(speed)) : speed;
    } else {
        int speed=word(v.vx);if(speed<0)speed=-speed;
        v.wheel_reload=speed<4 ? 4-speed : 0;
        if(word(v.idle_phase)!=4)v.idle_phase=add(v.idle_phase,0x4000);
        // Coasting loses momentum on slopes too. Omitting drag here creates
        // a lossless oscillator between opposing ramps after controls release.
        friction(v.vx,params.vehicle_drag);
    }
    v.x=add(v.x,v.vx);
    const int dx=v.vx<0 ? 0 : 28;
    if(cell(a,l,word(v.x)+dx,word(v.y)+8).flags==1 ||
       cell(a,l,word(v.x)+dx,word(v.y)+31).flags==1 ||
       (!(v.flags&Slope) && cell(a,l,word(v.x)+dx,word(v.y)+63).flags==1)) {
        v.x=static_cast<int32_t>(static_cast<uint32_t>(v.x)&0xfff00000);
        set_word(v.x,word(v.x)+(v.vx<0 ? 16 : 4));v.vx=0;
    }
}
void step_vehicle(Vehicle& v,Player& p,const Assets& a,Level& l,FixedParts* fixed) {
    v.ambient_visit=false;v.ambient_visits.clear();
    if(!v.active)return;
    const bool driving=p.mode==PlayerMode::Vehicle;
    const uint16_t control=(driving || v.handler==0x73fec) ? p.joystick : 0x80;
    const bool fire=driving && p.fire_edge;
    auto eject=[&]() {
        if(!driving || !(control&1) || !p.fire_held)return;
        const auto head=cell(a,l,word(v.x),word(v.y)-16);
        if(head.flags==1 || cell(a,l,word(v.x),word(v.y)).flags==1)return;
        if(cell(a,l,word(v.x),word(v.y)).kind==13 || cell(a,l,word(v.x),word(v.y)+16).kind==13 ||
           cell(a,l,word(v.x),word(v.y)+32).kind==13)return;
        exit_vehicle(v,p);
    };
    auto pose=[&]() {
        v.ambient_visit=true;v.ambient_charge=v.charge;v.ambient_suspended=v.bounce_index>=0;v.pose_bounce=v.bounce;
        wheels(v,control);
        v.body_frame=(v.flags&1) ? 0x6f67c : 0x6f666;
        if((v.flags&1) ? (control&8) : (control&4))v.body_frame=(v.flags&1) ? 0x6f6d4 : 0x6f692;
        const bool occupied=p.mode==PlayerMode::Vehicle || (v.handler==0x73fec && p.frame_address==0x6eca6 && !v.checkpoint_has_x);
        if(!occupied)v.body_frame=(v.flags&1) ? 0x6f88c : 0x6f876;
        v.lower_frame=(v.flags&1) ? 0x6f808 : 0x6f7f2;
        select_vehicle_charge_pose(v,p.physics_tick-1);
        v.ambient_visits.push_back({v.ambient_suspended,v.ambient_charge,p.frame_address,v.body_frame});
        if(animate_vehicle_water(v,p))wheels(v,control);
    };
    auto support=[&]() {
        pose();v.target_x=word(v.x);v.target_y=static_cast<int16_t>(word(v.y)+30);
        if(v.selection==1) {v.body_frame=0x6f6ea;v.wheel_frame=0x6f7b0;v.lower_frame=0x6f81e;}
        v.shaft.clear();if(!(v.flags&0x80000000))return;
        const int x=static_cast<int16_t>(v.anchor_x+8);
        const int y=static_cast<int16_t>(v.wheel_visible ? v.anchor_y-16 : v.camera_vs+196);
        const int distance=static_cast<uint16_t>((v.wheel_visible ? v.anchor_y : v.camera_vs+212)-v.target_y);
        int count=distance>>4;if(count>11)return;
        for(int i=0;i<count;++i)v.shaft.emplace_back(x,static_cast<int16_t>(y-16*i));
    };
    if(v.handler==0x742be){
        step_vehicle_horizontal(v,p,a,l,control);
        bool allow_up=true;
        if(cell(a,l,word(v.x),word(v.y)+24).kind==13){
            allow_up=false;
            set_word(v.vy,1);
            const auto center=cell(a,l,word(v.x),word(v.y)+24);
            const int cx=((uint16_t(word(v.x))>>4)*16);
            const int cy=center.row*16;
            const bool left=!cell(a,l,cx-16,cy-32).flags && cell(a,l,cx-16,cy).flags;
            const bool right=!cell(a,l,cx+48,cy-32).flags && cell(a,l,cx+48,cy).flags;
            if(left || right){
                allow_up=true;
                p.sound_event=0x120;v.water_anim_index=v.water_anim_delay=0;v.handler=0x74400;set_word(v.vy,-9);
                v.flags=(v.flags&~4u)|0x08000000;p.flags&=~4u;p.body_height=31;v.bounce_index=-1;
                anchors(v);pose();
            }
        }
        if(allow_up && (control&1)){v.idle_phase=0;v.vy=word(v.vy)==-3 ? -3*kOne : add(v.vy,-0x8000);}
        vertical(v,p,a,l,true,p.mode!=PlayerMode::Vehicle && (v.upgrades&16));
        if(driving){
            eject();
            if(p.mode!=PlayerMode::Vehicle){p.flags|=4;p.body_height=23;set_word(p.vy,-3);p.vx=0;}
        }
        anchors(v);pose();trigger_vehicle_weapon(v,p,control,fire);return;
    }
    if(v.handler==0x74400){
        step_vehicle_horizontal(v,p,a,l,control);vertical(v,p,a,l,false);
        if(v.flags&Ground){v.water_anim_index=v.water_anim_delay=0;v.handler=0x74006;}
        else {anchors(v);pose();enter_vehicle_water(v,p,a,l);return;}
    }
    if(bridge_handler(v.handler)) {
        if(v.handler==0x74d54)support();
        if(fixed)step_vehicle_bridge(v,p,a,l,*fixed);
        return;
    }
    if(v.handler==0x73fec) {anchors(v);pose();return;}
    if(v.handler==0x746fe) {
        if(v.flap_frame==0x6eca6) {
            if(driving && (p.direction_edges&4)) {v.flags&=~1u;if(v.selection>0) {--v.selection;v.resting_wheel=0x6f700;}support();return;}
            if(driving && (p.direction_edges&8)) {v.flags|=1;if(v.selection<2) {++v.selection;v.resting_wheel=0x6f758;}support();return;}
        }
        if(control&1) {
            if(fire) {eject();v.extension>>=1;v.handler=0x74a18;v.selection&=2;}
            else if(v.extension!=5000 && word(v.y)>16 && !cell(a,l,word(v.x),word(v.y)+8).flags && !cell(a,l,word(v.x)+27,word(v.y)+8).flags) {
                ++v.extension;set_word(v.y,word(v.y)-6);
            }
        } else if(control&2) {
            if(v.extension==0) {v.handler=0x74006;v.shaft.clear();return;}
            --v.extension;set_word(v.y,word(v.y)+6);
        }
        if(v.selection!=1)trigger_vehicle_weapon(v,p,control,fire);
        else if(driving && (v.upgrades&1) && p.fire_held && !(control&3)) {
            v.handler=0x74bae;p.sound_event=0x18;v.bridge_left=v.bridge_right=0;
        }
        support();return;
    }
    if(v.handler==0x74a18) {
        if(v.extension==0) {v.handler=0x74006;v.shaft.clear();return;}
        --v.extension;set_word(v.y,word(v.y)+12);support();return;
    }
    if(v.handler==0x74006) {
        trigger_vehicle_weapon(v,p,control,fire);
        step_vehicle_horizontal(v,p,a,l,control);
        vertical(v,p,a,l,false);
        if(v.bounce_index>=0 && (v.flags&Ground)) {
            if(v.bounce_index==0)p.sound_event=0x102;
            const int n=bounce_table[v.bounce_index];
            if(n==-1)v.bounce_index=-1;
            else { v.bounce=n;++v.bounce_index; }
        }
    } else if(v.handler==0x742b4) {
        // Its drawing/anchor phase precedes vertical movement in the original.
        anchors(v);pose();
        vertical(v,p,a,l,true);return;
    } else return;
    anchors(v);pose();
    if((v.flags&Ground) && v.vx==0 && control==0x81 && ++v.stationary_up==10) {
        v.handler=0x746fe;v.selection=(v.flags&1) ? 2 : 0;v.stationary_up=0;
    }
    eject();
    if(v.flags&Ground) {
        const bool releasing=(v.upgrades&4) && !(control&2) && v.charge;
        charge_vehicle_jump(v,p,control);
        if(releasing){anchors(v);pose();}
    }
    enter_vehicle_water(v,p,a,l);
}
void open_vehicle_flap(Vehicle& v) {
    v.flap_index=v.flap_delay=0;v.flap_handler=0x763c0;v.flap_frame=0x6fe90+((v.flags&1) ? 0 : 0x6e);
}
void close_vehicle_flap(Vehicle& v) { v.flap_handler=0x76416;v.flap_index=v.flap_delay=0; }
void step_vehicle_flap(Vehicle& v) {
    if(v.flap_handler==0x6e2ea)return;
    v.flap_x=v.target_x;v.flap_y=static_cast<int16_t>(v.target_y+v.bounce);
    if(v.flap_handler==0x763c0 && (v.flap_frame==0x6fee8 || v.flap_frame==0x6ff56))return;
    constexpr uint32_t opening[]={0x6fe90,0x6fea6,0x6febc,0x6fed2,0x6fee8};
    constexpr uint32_t closing[]={0x6fee8,0x6fed2,0x6febc,0x6fea6,0x6fe90,0x6eca6};
    const int count=v.flap_handler==0x763c0 ? 5 : 6;
    v.flap_frame=(v.flap_handler==0x763c0 ? opening : closing)[v.flap_index];
    if(v.flap_delay)--v.flap_delay;
    else { v.flap_delay=4;v.flap_index=(v.flap_index+1)%count; }
    if(v.flap_frame==0x6eca6) { v.flap_handler=0x6e2ea;return; }
    if(!(v.flags&1))v.flap_frame+=0x6e;
}
}
