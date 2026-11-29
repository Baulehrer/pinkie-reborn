#include "original_data.hpp"
#include <optional>
#include "egg.hpp"
#include "vehicle.hpp"

namespace pinkie {
namespace {
#include "hatch_tables.inc"
constexpr uint32_t Ground = 0x40000000, Slope = 0x20000000;
int word(int32_t n) { return static_cast<int16_t>(static_cast<uint32_t>(n) >> 16); }
void set_word(int32_t& n, int v) { n = static_cast<int32_t>((static_cast<uint32_t>(v) << 16) | (static_cast<uint32_t>(n) & 65535)); }
int32_t add(int32_t a, int32_t b) { return static_cast<int32_t>(static_cast<uint32_t>(a) + static_cast<uint32_t>(b)); }
bool within(int n, unsigned limit) { return static_cast<uint16_t>(n) < limit; }
struct Cell { uint8_t kind = 0, flags = 0; int row = 0, col = 0; };
Cell cell(const Assets& a, const Level& l, int x, int y) {
    const int col = (static_cast<uint16_t>(x) >> 4) - 4, row = static_cast<uint16_t>(y) >> 4;
    if (col < 0 || row < 0 || col >= l.w || row >= l.h) return {0,0,row,col};
    const auto id = l.ids[static_cast<size_t>(row)*l.w+col];
    return {a.tile_class(id), a.collision_flags(id), row, col};
}
void friction(int32_t& v, int32_t amount) {
    if (v < 0) { v = add(v, amount); if (v > 0) v = 0; }
    else if (v > 0) { v = add(v, -amount); if (v < 0) v = 0; }
}
void gravity(Egg& e, int increment, int terminal) {
    e.vy = word(e.vy) == terminal ? terminal*kOne : add(e.vy, increment);
}
// 0x75ec4/0x75eb6 and shared slope helper with the egg's (20,-16) adapter.
Cell vertical(Egg& e, const Assets& a, const Level& l, bool floating) {
    if (!floating) e.flags &= ~(Ground|Slope);
    gravity(e, floating ? 0x400 : kOne, floating ? 1 : 8);
    e.y = add(e.y, e.vy);
    int x = word(e.x), y = word(e.y);
    Cell last{0,0,e.probe_row,e.probe_col};
    if (e.vy < 0) {
        last = cell(a,l,x+8,y);
        if (last.flags != 1) last = cell(a,l,x+15,y);
        if (last.flags == 1) { e.vy = 0; e.y = static_cast<int32_t>(static_cast<uint32_t>(e.y) & 0xfff00000); set_word(e.y,word(e.y)+16); }
    } else {
        e.slope_vx = e.slope_vy = 0; e.flags &= ~Slope;
        for (int offset : {0,-16}) {
            const auto probe = cell(a,l,x+16,y+20+offset);
            const auto* profile = a.slope(probe.kind);
            if (!profile) continue;
            const int height = profile->height[static_cast<uint16_t>(x)&15];
            if (height == 255) continue;
            const int surface = probe.row*16+height+16;
            e.slope_vx = profile->vx; e.slope_vy = profile->vy;
            if (within(word(e.y)+35-surface,18)) { set_word(e.y,surface-32); e.vy=kOne; e.flags|=Slope|Ground; }
        }
        // The slope helper preserves its caller's A2. When no slope, foot probes
        // determine the A2 subsequently read by the water-entry branch.
        if (!(e.flags&Slope)) {
            last = cell(a,l,x+8,word(e.y)+16);
            if (!last.flags) last = cell(a,l,x+23,word(e.y)+16);
            if (last.flags) { set_word(e.y,word(e.y)&~15); e.vy=0; e.flags|=Ground; }
        }
    }
    e.probe_col=last.col; e.probe_row=last.row;
    return last;
}
void drop(Egg& e, Player& p, bool floating=false) {
    e.handler = floating ? 0x75bf8 : 0x7558c;
    if (floating) e.cooldown=25;
    set_word(e.x,word(p.x)); e.frame=0x6fbe6; p.sound_event=0x48;
    if (e.flags&0x08000000) { e.frame=0x6fc12; if (!(e.flags&4)) e.handler=0x75a4a; }
    e.vy=0; p.flags&=~8u;
}
struct Pose { uint32_t player, egg, special; int dx, dy; };
std::array<Pose,22> egg_poses() {
    constexpr OriginalValues<uint32_t> values{0x75f78,22*5};
    std::array<Pose,22> poses{};
    for(size_t i=0;i<poses.size();++i)
        poses[i]={values[i*5],values[i*5+1],values[i*5+2],
                  static_cast<int32_t>(values[i*5+3]),static_cast<int32_t>(values[i*5+4])};
    return poses;
}
bool deposit(Egg& e, Player& p, Vehicle* v) {
    if(!v || !v->active || !(p.flags&8) || !(p.flags&Ground) ||
       !within(word(p.x)+15-v->anchor_x,31) || !within(v->anchor_y-word(p.y),32))return false;
    p.flags&=~8u;++v->delivered;
    const unsigned reward=v->delivered==1 ? 100 : (v->delivered==2 ? 500 : 1000);
    p.score+=reward;p.money+=reward;
    p.sound_event=0x72;e.handler=0x76318;set_word(e.vy,-8);
    e.frame=e.flags&0x08000000 ? 0x6fc12 : 0x6fbe6;open_vehicle_flap(*v);return true;
}
void carried(Egg& e, Player& p, bool fire, Vehicle* vehicle) {
    if (p.flags&4) { drop(e,p); return; }
    set_word(e.x,word(p.x)); set_word(e.y,word(p.y));
    for (const auto& pose : egg_poses()) if (pose.player == p.frame_address) {
        e.frame = e.flags&0x08000000 ? pose.special : pose.egg;
        set_word(e.x,word(e.x)+pose.dx); set_word(e.y,word(e.y)+pose.dy); break;
    }
    if (fire && !deposit(e,p,vehicle)) drop(e,p);
}
void pickup(Egg& e, Player& p, bool& fire, Vehicle* vehicle) {
    p.sound_event=0x78; e.handler=0x76134; e.frame=0x6fcd8; e.flags&=~4u;
    p.flags|=8; fire=false; carried(e,p,false,vehicle);
}
void float_step(Egg& e, Player& p, const Assets& a, Level& l) {
    if (e.cooldown) --e.cooldown;
    else if (within(word(e.x)+8-word(p.x),16)) {
        if (p.vy>=0 && within(word(e.y)-8-word(p.y),4)) e.vy=p.vy;
        if (e.vy>=0 && within(word(p.y)-word(e.y),8)) { e.handler=0x75b82; p.flags|=8; return; }
    }
    if (p.vx && within(word(e.y)+16-word(p.y),32) &&
        within((p.flags&1) ? word(e.x)-12-word(p.x) : word(p.x)-12-word(e.x),4)) { e.vx=p.vx; e.vy=0; }
    if (e.vx) {
        e.x=add(e.x,e.vx);
        const int dx=e.vx<0 ? 8 : 23;
        if (cell(a,l,word(e.x)+dx,word(e.y)).flags || cell(a,l,word(e.x)+dx,word(e.y)+15).flags) {
            set_word(e.x,(word(e.x)&~15)+8); e.vx=0;
        }
        friction(e.vx,0x4000);
    }
    vertical(e,a,l,true);
    const auto probe=cell(a,l,word(e.x)+16,word(e.y)+8);
    e.probe_col=probe.col; e.probe_row=probe.row;
    const int kind=probe.kind;
    if (kind==12 && word(e.vy)!=-2) e.vy=add(e.vy,-0x2000);
    if (e.vy<0 && kind==13) set_word(e.vy,1);
    if (kind>=120 && kind<=123) e.handler=0x75d6c;
}
void walls(Egg& e,const Assets& a,const Level& l) {
    const auto probe=cell(a,l,word(e.x)+((e.flags&1) ? 23 : 7),word(e.y)+8);
    e.probe_col=probe.col;e.probe_row=probe.row;
    if(probe.flags==1) {
        if(e.flags&1) { set_word(e.vx,-2);e.flags&=~1u; }
        else { set_word(e.vx,2);e.flags|=1; }
    }
}
template<class Frames> void sequence(Egg& e,const Frames& frames,int delay,int wrap=0) {
    const int index=static_cast<uint16_t>(e.crack_impulse)/4;
    e.frame=frames[index];
    if(e.animation_delay)--e.animation_delay;
    else {
        e.animation_delay=delay;e.crack_impulse=static_cast<int16_t>(e.crack_impulse+4);
        if(wrap && e.crack_impulse==wrap*4)e.crack_impulse=0;
    }
}
void creature_frame(Egg& e) {
    if(e.handler==0x75a4a) {
        constexpr uint32_t left[]={0x6fc54,0x6fc6a,0x6fc80,0x6fc6a};
        constexpr uint32_t right[]={0x6fc96,0x6fcac,0x6fcc2,0x6fcac};
        e.frame=(e.flags&1) ? right[0] : left[0];
        if(e.flags&Ground)sequence(e,(e.flags&1) ? right : left,2,4);
    } else {
        e.frame=e.handler==0x77082 ? 0x6fc6a : 0x6fc54;
        if(e.flags&1)e.frame+=0x42;
    }
}
uint8_t marker(Egg& e,const Level& l) {
    const int col=(static_cast<uint16_t>(word(e.x)+12)>>4)-4;
    const int row=static_cast<uint16_t>(word(e.y)+8)>>4;
    const int index=row*120+col;
    const int cursor=16000+index; // ACE20 relative to A8FA0; independent fixed stride.
    e.probe_row=cursor/120;e.probe_col=cursor%120;
    for(const auto& [cell,type]:l.lst)if(cell==index)return type;
    return 0;
}
void marker_action(Egg& e,uint8_t type,OriginalRandom* random) {
    constexpr uint32_t latch=0x10000000;
    if(type==0) {e.flags&=~latch;return;}
    if(type>12 || (e.flags&latch))return;
    e.flags|=latch;
    if(!random)return; // Caller must supply the original shared random stream.
    const int action=marker_actions[(type-1)*8+((e.flags&1) ? 4 : 0)+(random->next()&3)];
    if(action==254)e.flags&=~1u;
    else if(action==255)e.flags|=1;
    else if(action) { e.handler=0x77082;e.jump_script=0x771b8+(action-1)*8;e.flags&=~latch; }
}
std::optional<JumpScript> jump_script(const Egg& e) {
    if(e.jump_script==0x771b8)return jump_scripts[0];
    if(e.jump_script==0x771c0)return jump_scripts[1];
    return {}; // Other species/marker-13 aliases are outside the S1 egg contract.
}
void creature(Egg& e,Player& p,const Assets& a,Level& l,OriginalRandom* random) {
    if(!(e.flags&Ground))friction(e.vx,0x400);
    else {
        const int direction=(e.flags&1) ? 1 : -1;
        e.vx=add(e.vx,direction*0x4000);
        int32_t v=direction<0 ? static_cast<int32_t>(0u-static_cast<uint32_t>(e.vx)) : e.vx;
        if(word(v)==3 || word(v)==4)v=3*kOne;
        e.vx=direction<0 ? static_cast<int32_t>(0u-static_cast<uint32_t>(v)) : v;
    }
    e.x=add(e.x,e.vx);walls(e,a,l);
    const auto last=vertical(e,a,l,false);
    if(cell(a,l,(last.col+4)*16,(last.row-1)*16).kind==13) {
        e.frame=0x6fc12;e.handler=0x75bf8;e.flags|=4;set_word(e.vy,0);float_step(e,p,a,l);return;
    }
    const auto type=marker(e,l);if(type<14)marker_action(e,type,random);
    creature_frame(e);
    if((e.flags&Ground) && (static_cast<uint32_t>(p.vy)>>24)==0 && !(p.flags&Ground) &&
       within(word(e.x)+12-word(p.x),32) && within(word(e.y)-28-word(p.y),12)) {
        set_word(p.vy,-6);p.sound_event=0x30;e.handler=0x7558c;e.frame=0x6fc12;e.recovery_delay=75;
    }
}

}
void release_egg(Egg& e, Player& p) {
    if (e.handler!=0x76134) return;
    p.flags&=~8u; e.flags|=p.flags&1; e.handler=0x7567c;
    e.frame=e.flags&0x08000000 ? 0x6fc12 : 0x6fbe6;
    if (e.flags&0x08000000) e.crack_impulse=e.animation_delay=0;
    set_word(e.vy,-4);
}
void step_egg(Egg& e, Player& p, const Assets& a, Level& l, bool& fire, uint32_t tick, Vehicle* vehicle, OriginalRandom* random) {
    e.shell_events=0;
    // OBJ_UPDATE_LOOP 0x6e2de loads A2 with the handler before JSR (A2).
    // A slope hit preserves that cursor; its preceding code byte maps to class 0.
    const int cursor=static_cast<int>(e.handler)-0xa8fa0;
    e.probe_row=cursor<0 ? (cursor-119)/120 : cursor/120;
    e.probe_col=cursor-e.probe_row*120;
    switch (e.handler) {
    case 0x75a4a: creature(e,p,a,l,random);return;
    case 0x75846:
        if(e.crack_impulse==80) {e.handler=0x75888;e.crack_impulse=e.animation_delay=0;++e.shell_events;e.shell_x=word(e.x);e.shell_y=word(e.y);}
        else sequence(e,rebreak_frames,3);
        return;
    case 0x75888: {
        e.frame=0x6fdca;
        const int offset=lift_offsets[static_cast<uint16_t>(e.crack_impulse)/2];
        if(offset==100)e.handler=0x758c0;
        else {set_word(e.y,word(e.y)+offset);e.crack_impulse=static_cast<int16_t>(e.crack_impulse+2);}
        return;
    }
    case 0x758c0:
        set_word(e.x,word(e.x)+((e.flags&1) ? 8 : -8));e.frame=(e.flags&1) ? 0x6fe64 : 0x6fe38;
        if(tick&2)e.frame+=22;
        if(!(e.flags&0x80000000)) {
            const int col=e.probe_col,row=e.probe_row;e={};e.frame=0x6eca6;e.handler=0x6e2ea;e.probe_col=col;e.probe_row=row;
        }
        return;
    case 0x77082:
        friction(e.vx,0x8000);e.x=add(e.x,e.vx);
        if(!e.vx) {
            e.handler=0x770be;
            if(e.flags&0x80000000)p.sound_event=0xd2;
            if(const auto script=jump_script(e))e.jump_phase=script->duration;
        }
        creature_frame(e);return;
    case 0x770be:
        if(const auto script=jump_script(e)) {
            set_word(e.x,word(e.x)+script->rise_dx);set_word(e.y,word(e.y)-script->lift);
            e.jump_phase=static_cast<uint8_t>(e.jump_phase-1);
            if(!e.jump_phase) {e.handler=0x770f8;set_word(e.vy,-script->lift);}
        }
        creature_frame(e);return;
    case 0x770f8:
        if(const auto script=jump_script(e))set_word(e.x,word(e.x)+script->fall_dx);
        vertical(e,a,l,false);
        if(e.flags&Ground) {e.vx=0;e.handler=0x75a4a;}
        creature_frame(e);return;
    case 0x76318:
        if(vehicle && vehicle->active) {
            const int target=static_cast<int16_t>(vehicle->target_x+((vehicle->flags&1) ? -4 : 4));
            e.vx=word(e.x)==target ? 0 : (word(e.x)<target ? kOne : -kOne);
            e.x=add(e.x,e.vx);gravity(e,0x8000,6);e.y=add(e.y,e.vy);
            if(e.vy>=0 && within(vehicle->target_y-4-word(e.y),15)) {
                vehicle->remaining_mask^=static_cast<uint8_t>(e.slot_mask);
                const int col=e.probe_col,row=e.probe_row;
                e={};e.frame=0x6eca6;e.handler=0x6e2ea;e.probe_col=col;e.probe_row=row;close_vehicle_flap(*vehicle);
            }
        }
        return;
    case 0x76134: carried(e,p,fire,vehicle); return;
    case 0x75b82:
        set_word(e.x,word(p.x)); set_word(e.y,word(p.y)-4);
        if (p.mode==PlayerMode::WaterHazard) { drop(e,p,true); return; }
        if (fire && !deposit(e,p,vehicle)) drop(e,p,true);
        if (!(p.flags&4)) pickup(e,p,fire,vehicle);
        return;
    case 0x75bf8: float_step(e,p,a,l); return;
    case 0x75d6c: {
        const auto probe=cell(a,l,word(e.x)+16,word(e.y)+8);
        e.probe_col=probe.col; e.probe_row=probe.row;
        const int kind=probe.kind;
        if (kind==120 || kind==121) { const int v=kind==120 ? -8 : 8; set_word(e.y,word(e.y)+v); set_word(e.vy,v); e.vx=0; }
        else if (kind==122 || kind==123) { const int v=kind==122 ? -8 : 8; set_word(e.x,word(e.x)+v); set_word(e.vx,v); e.vy=0; }
        else {
            e.handler=0x75df4;
            if (!e.vx && !e.vy) e.handler=0x75bf8;
            else { friction(e.vx,0x18000); e.x=add(e.x,e.vx); friction(e.vy,0x18000); e.y=add(e.y,e.vy); }
        }
        return;
    }
    case 0x75df4:
        if (!e.vx && !e.vy) { e.handler=0x75bf8; return; }
        friction(e.vx,0x18000); e.x=add(e.x,e.vx);
        friction(e.vy,0x18000); e.y=add(e.y,e.vy); return;
    case 0x7558c: case 0x7567c: case 0x756f0: break;
    default: return; // Empty slots or states outside the type-2 contract.
    }
    const uint32_t entry=e.handler;
    if (entry==0x756f0 && e.crack_impulse==-8 && (tick&3)==0) {
        if (e.frame==0x6fbe6) {e.frame=0x6fc12;++e.shell_events;e.shell_x=word(e.x);e.shell_y=word(e.y);}
        else if (e.frame==0x6fc12) e.frame=0x6fc28;
        else if (e.frame==0x6fc28) e.frame=0x6fc3e;
    }
    const auto last=vertical(e,a,l,false);
    // A2 is a tile cursor after a probe, or the handler cursor after a slope.
    const auto above=cell(a,l,(last.col+4)*16,(last.row-1)*16);
    if (entry!=0x756f0 && above.kind==13) {
        e.handler=0x75bf8; e.flags|=4; set_word(e.vy,0); float_step(e,p,a,l); return;
    }
    if (entry==0x7567c) {
        if (e.flags&Ground) {
            e.crack_impulse=e.animation_delay=0;
            if(e.flags&0x08000000) {e.handler=0x75846;p.sound_event=0x42;}
            else {e.crack_impulse=-2;e.handler=0x756f0;p.sound_event=0x3c;}
        }
        return;
    }
    if (entry==0x756f0) {
        if (e.flags&Ground) {
            if (e.crack_impulse==-8) { e.handler=0x75a4a; e.crack_impulse=e.animation_delay=0; e.flags|=0x08000000; }
            else { e.crack_impulse-=2; set_word(e.vy,e.crack_impulse); }
        }
        return;
    }
    friction(e.vx,0x4000); e.x=add(e.x,e.vx);
    if (fire && p.mode==PlayerMode::Normal && !(p.flags&8) &&
        within(word(e.x)+16-word(p.x),32) && within(word(e.y)-word(p.y),48)) { pickup(e,p,fire,vehicle); return; }
    if(e.flags&0x08000000) {
        walls(e,a,l);e.recovery_delay=static_cast<int16_t>(e.recovery_delay-1);
        if(e.recovery_delay==0) {e.handler=0x75a4a;return;}
    }
    if (!(e.flags&4)) {
        if (!(e.flags&Ground) && e.vy>=0) ++e.air_ticks;
        else { if (e.air_ticks>24) { e.handler=0x7567c; e.frame=0x6fbe6; set_word(e.vy,-4); } e.air_ticks=0; }
    }
}
void step_shell_fragment(ShellFragment& f,bool visible) {
    if(!f.active)return;
    f.x=add(f.x,f.vx);f.vy=word(f.vy)==8 ? 8*kOne : add(f.vy,0x8000);f.y=add(f.y,f.vy);
    if(!visible) {f={};f.active=false;}
}

}
