#include "portal.hpp"
namespace pinkie {
namespace {
void clear(PortalActor& a){a={};}
int32_t set_word(int32_t value,int word) {return static_cast<int32_t>((uint32_t(value)&65535)|(uint32_t(uint16_t(word))<<16));}
}
void PortalSequence::begin_entry(const ObjectRecord& marker,Player& p,Vehicle& v,const Checkpoint* checkpoint,int16_t level) {
    *this={};mode=1;frame_shift=1000;center_x=marker.px;center_y=marker.py;
    auto& source=actors[12];source.frame=0x6f5e2;source.handler=0x77f9e;source.x=center_x*kOne;source.y=center_y*kOne;
    p.mode=PlayerMode::Portal;p.frame_address=0x6eca6;p.x=(marker.px+10)*kOne;p.y=(marker.py-16)*kOne;
    p.flags=(!marker.payload.empty() && marker.payload[0])?1:0;p.vx=p.vy=0;p.water_air=480;v.active=false;
    on_foot_entry=checkpoint && checkpoint->captured;
    if(on_foot_entry)checkpoint->restore(v,level);
    p.portal_camera=true;p.portal_view_x=(on_foot_entry?p.x:v.x)>>16;p.portal_view_y=(on_foot_entry?p.y:v.y)>>16;
}
void PortalSequence::begin_exit(int gate_y,Player& p,Vehicle& v) {
    p.portal_camera=true;p.portal_view_x=(p.frame_address==0x6eca6?v.x:p.x)>>16;p.portal_view_y=(p.frame_address==0x6eca6?v.y:p.y)>>16;
    p.mode=PlayerMode::Portal;v.handler=0x6e2ea;
    *this={};mode=2;frame_shift=1000;
    center_x=static_cast<int16_t>(((p.frame_address==0x6eca6?v.x:p.x)>>16)-8);
    center_y=static_cast<int16_t>(gate_y&~15);
    auto& source=actors[12];source.frame=0x6f5e2;source.handler=0x77f9e;source.x=p.frame_address==0x6eca6?center_x*kOne:set_word(p.x,center_x);source.y=center_y*kOne;
}
void PortalSequence::rays(uint32_t tick) {
    for(unsigned i=0;i<10;++i)actors[i].x=20000;
    unsigned offset=0;
    for(int i=0;i<=height/8;++i) {
        auto& a=actors[i];a.x=set_word(a.x,center_x);a.y=set_word(a.y,center_y-height+i*8);
        a.frame=0x6f482+22*((tick&15)>>1)-offset;
        if(a.frame<0x6f482)a.frame+=176;
        if(i&1){a.frame+=176;offset+=44;if(offset==176)offset=0;}
    }
}
void PortalSequence::release(Player& p,Vehicle& v,Checkpoint* checkpoint) {
    if(mode==2) {
        if(p.frame_address==0x6eca6)v.active=false;
        p.mode=PlayerMode::Portal;p.frame_address=0x6eca6;
        return;
    }
    p.invulnerable=0;p.jump_ticks=p.forced_jump_ticks=0;p.air_ticks=0;
    p.vx=set_word(p.vx,0);p.vy=set_word(p.vy,0);
    if(on_foot_entry) {
        p.mode=PlayerMode::Normal;p.frame_address=0x6eca6;
        return;
    }
    if(checkpoint)checkpoint->board();
    p.mode=PlayerMode::Vehicle;p.frame_address=0x6eca6;
    p.x=set_word(p.x,20000);p.y=set_word(p.y,20000);p.skid_ticks=0;p.water_air=480;
    v.active=true;v.handler=0x74006;v.bounce_index=-1;v.resting_wheel=(v.flags&1)?0x6f758:0x6f700;
}
void PortalSequence::step(Player& p,Vehicle& v,uint32_t tick,Checkpoint* checkpoint) {
    if(!mode)return;
    // Original ascending fixed-pool pass: leading ray before source slot 12.
    auto& lead=actors[0];
    if(lead.handler==0x78068) {
        rays(tick);
        if(height==72){lead.timer=25;lead.handler=0x7820e;release(p,v,checkpoint);}
        else height+=4;
    } else if(lead.handler==0x7820e) {
        rays(tick);if(!--lead.timer){lead.handler=0x7822e;p.sound_event=0x2a;}
    } else if(lead.handler==0x7822e) {
        rays(tick);
        if(height)height-=4;
        else for(unsigned i=0;i<10;++i)clear(actors[i]);
    }
    auto& source=actors[12];
    switch(source.handler) {
    case 0x77f9e:if(static_cast<uint16_t>(tick)==10){source.handler=0x77fbc;frame_shift-=1000;}break;
    case 0x77fbc:
        if(!(tick&1)) {
            source.frame+=22;
            if(source.frame==0x6f63a){p.sound_event=0x24;source.handler=0x77ff8;source.frame=0x6f624;source.timer=12;}
        }break;
    case 0x77ff8:
        if(!--source.timer) {
            source.timer=12;
            for(unsigned i=0;i<10;++i) {
                auto& ray=actors[i];ray.frame=0x6f482;ray.handler=i?0x6e2ea:0x78068;ray.x=set_word(ray.x,source.x>>16);ray.y=set_word(ray.y,source.y>>16);
            }
            height=0;source.handler=0x782fe;
        }break;
    case 0x782fe:
        if(lead.handler==0x6e2ea && !(tick&1)) {
            source.frame-=22;
            if(source.frame==0x6f5cc){clear(source);mode=0;}
        }break;
    default:break;
    }
}
}
