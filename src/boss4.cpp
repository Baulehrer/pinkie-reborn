#include "original_data.hpp"
#include "boss4.hpp"
#include "gate.hpp"
namespace pinkie {
namespace {
#include "boss4_data.inc"
int word(int32_t n){return static_cast<int16_t>(uint32_t(n)>>16);}
int wrap(int n){return static_cast<int16_t>(n);}
void set_word(int32_t& n,int v){n=static_cast<int32_t>((uint32_t(uint16_t(v))<<16)|(uint32_t(n)&65535));}
}
int Boss4::allocate_actor(){const int slot=allocate();if(slot>=0)actors[slot].flags=0x80000000;return slot;}
void Boss4::stamp(uint32_t resource){
    pose=resource;
    for(const auto& patch:patches)if(patch.resource==resource){
        for(int row=0;row<patch.h;++row)for(int col=0;col<patch.w;++col)visual.ids[(row+47)*visual.w+col+34]=patch.ids[row*patch.w+col];
        return;
    }
}
void Boss4::start(const Assets& assets,Player& p,bool intro,OriginalRandom seed){
    *this={};random=seed;const auto* arena=assets.boss_arena();if(!arena || arena->section!=4)return;
    active=true;motion=boss_motion(*arena);visual=*assets.level_at(0);
    for(int i=0;i<7;++i){const int slot=allocate_actor();auto& a=actors[slot];a.frame=0x6ecc6;a.handler=0x6c21c;a.x=a.base_x=64+i*48;a.y=944;}
    for(const auto& position:platform_positions){const int slot=allocate_actor();auto& a=actors[slot];a.frame=0x70a98;a.x=position[0];a.y=position[1];}
    if(intro){portal.begin_entry({1,arena->portal_x,arena->portal_y,{}},p,parked);portal.on_foot_entry=true;p.portal_view_x=word(p.x);p.portal_view_y=word(p.y);}
    actor_camera=boss_actor_camera(word(p.x));actor_camera.vs=boss_vertical_camera(word(p.y));
}
void Boss4::prepare(const Player& p,const Assets& assets){
    prepare_background(true);
    actor_camera=boss_actor_camera(word(p.x));actor_camera.vs=boss_vertical_camera(word(p.y));
    for(auto& a:actors)if(const auto* f=assets.frame_at(a.frame)){const int x=a.x+f->x_offset-actor_camera.hs-camera_shake.offset-64,y=a.y+f->y_offset-actor_camera.vs;
        if(x<320 && x+f->width>0 && y<192 && y+f->height>0)a.flags|=0x80000000;else a.flags&=~0x80000000u;}
}
void Boss4::damage(Player& p){
    const int x=word(p.x),y=word(p.y);
    bool hit=false;
    if(pose==0x92280 || pose==0x9232a)hit=(uint16_t(x-790-motion.offset_x)<156 && uint16_t(y-784-motion.offset_y)<32) || (uint16_t(x-760-motion.offset_x)<216 && uint16_t(y-784-motion.offset_y)<144);
    else if(pose==0x923d4)hit=uint16_t(x-784-motion.offset_x)<152 && uint16_t(y-752-motion.offset_y)<176;
    if(hit)request_player_damage(p);
}
void Boss4::phase(Player& p){
    if(step_boss_wait(motion) || motion.phase==0x6e2ea)return;
    switch(motion.phase){
    case 0x6b08a:motion.vx=2;motion.phase=0x6b09c;[[fallthrough]];
    case 0x6b09c:
        stamp((clock&8)?0x92280:0x9232a);
        if(motion.offset_x<=-880 || motion.offset_x>=198)motion.vx=wrap(-motion.vx);
        if(motion.offset_x==-336 || motion.offset_x==-520 || motion.offset_x==-168){motion.phase=0x6b36a;p.sound_event=0x14a;saved_vx=motion.vx;motion.vx=0;}
        if(!(p.flags&0x40000000) && !(uint32_t(p.vy)>>24) && uint16_t(word(p.x)-848-motion.offset_x)<48 && uint16_t(word(p.y)-752-motion.offset_y)<16){
            stun=100;motion.phase=0x6b2b4;saved_vx=motion.vx;motion.vx=0;++hits;completed=hits;set_word(p.vy,-12);p.sound_event=0x7e;
        }else damage(p);
        break;
    case 0x6b2b4:
        stamp((clock&4)?0x92280:0x9232a);
        if(!--stun){
            if(hits==5){const int slot=allocate_actor();if(slot>=0){auto& a=actors[slot];a.frame=0x704c0;a.handler=0x6c110;a.x=wrap(motion.offset_x+864);a.y=wrap(motion.offset_y+848);a.vy=-8*kOne;}
                p.sound_event=0xe4;motion.phase=0x6c0e2;motion.vy=8;
            }else{motion.phase=0x6b09c;motion.vx=saved_vx;}
        }
        break;
    case 0x6b36a:
        damage(p);++jump;
        if(static_cast<int8_t>(jump)<8){motion.vy=16;if(jump==2 || jump==4)stamp(0x923d4);break;}
        jump=20;
        if(motion.vy!=-16){--motion.vy;if(motion.vy==6)stamp(0x923d4);if(motion.vy==1)stamp(0x92280);}
        if(motion.offset_y>0){motion.visual_y=motion.offset_y=motion.vy=0;p.sound_event=0x90;motion.phase=0x6b09c;jump=0;motion.vx=saved_vx;}
        break;
    case 0x6c0e2:
        if(motion.vy==-32){motion.phase=0x6e2ea;motion.vx=motion.vy=0;}else --motion.vy;
        break;
    default:break;
    }
}
void Boss4::step(Player& p,Level& collision,const Assets& assets){
    (void)collision;(void)assets;++clock;
    for(auto& a:actors){
        if(a.handler==0x6c21c)a.x=wrap((actor_camera.hs&~15)+a.base_x);
        else if(a.handler==0x6c110){
            if(a.y>=928){a.handler=0x77bde;exit_open=true;gate_x=a.x;gate_y=a.y;}
            else{a.vy=word(a.vy)==6?6*kOne:static_cast<int32_t>(uint32_t(a.vy)+0x8000);const uint32_t y=(uint32_t(uint16_t(a.y))<<16)|a.fraction_y;const uint32_t moved=y+uint32_t(a.vy);a.y=static_cast<int16_t>(moved>>16);a.fraction_y=moved&65535;}
        }else if(a.handler==0x77bde){const auto gate=step_gate(a.x,a.y,word(p.x),word(p.y),clock,bool(a.flags&0x80000000),false,false);a.y=gate.y;gate_y=a.y;}
    }
    advance_boss_offsets(motion);phase(p);enforce_boss_damage(p);step_portal_and_exit(p);
}
}
