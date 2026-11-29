#include "original_data.hpp"
#include "boss3.hpp"
#include "walker.hpp"
#include "gate.hpp"
namespace pinkie {
namespace {
#include "boss3_data.inc"
uint16_t read_word(uint32_t address){const auto i=address-0x6a664;return uint16_t(scripts[i])<<8|scripts[i+1];}
uint32_t read_long(uint32_t address){return uint32_t(read_word(address))<<16|read_word(address+2);}
int word(int32_t n){return static_cast<int16_t>(uint32_t(n)>>16);}
int wrap(int n){return static_cast<int16_t>(n);}
void set_word(int32_t& n,int v){n=static_cast<int32_t>((uint32_t(uint16_t(v))<<16)|(uint32_t(n)&65535));}
int grid(uint32_t address){return static_cast<int>(address-0xa8fa0);}
}
int Boss3::allocate_actor(){const int slot=allocate();if(slot>=0)actors[slot].flags=0x80000000;return slot;}
void Boss3::write(int address,uint8_t value){const int row=address/120,col=address%120;if(row>=0 && row<visual.h && col>=0 && col<visual.w)visual.ids[row*visual.w+col]=value;}
void Boss3::stamp(uint32_t resource,int destination){for(const auto& patch:patches)if(patch.resource==resource){for(int row=0;row<patch.h;++row)for(int col=0;col<patch.w;++col)write(destination+row*120+col,patch.ids[row*patch.w+col]);return;}}
void Boss3::start(const Assets& assets,Player& p,bool intro,OriginalRandom seed){
    *this={};random=seed;const auto* arena=assets.boss_arena();if(!arena || arena->section!=3)return;
    active=true;motion=boss_motion(*arena);visual=*assets.level_at(0);
    for(int i=0;i<7;++i){const int slot=allocate_actor();auto& a=actors[slot];a.frame=0x6ecc6;a.handler=0x6c21c;a.x=a.base_x=64+i*48;a.y=944;}
    if(intro){portal.begin_entry({1,arena->portal_x,arena->portal_y,{}},p,parked);portal.on_foot_entry=true;p.portal_view_x=word(p.x);p.portal_view_y=word(p.y);}
    actor_camera=boss_actor_camera(word(p.x));actor_camera.vs=boss_vertical_camera(word(p.y));
}
void Boss3::prepare(const Player& p,const Assets& assets){
    prepare_background(true);
    actor_camera=boss_actor_camera(word(p.x));actor_camera.vs=boss_vertical_camera(word(p.y));
    for(auto& a:actors)if(const auto* f=assets.frame_at(a.frame)){const int x=a.x+f->x_offset-actor_camera.hs-camera_shake.offset-64,y=a.y+f->y_offset-actor_camera.vs;
        if(x<320 && x+f->width>0 && y<192 && y+f->height>0)a.flags|=0x80000000;else a.flags&=~0x80000000u;}
}
void Boss3::configure(){
    constexpr uint32_t moves[]={0x6a664,0x6a696,0x6a6f0,0x6a7a6};
    constexpr uint32_t firing[]={0x6aa6a,0x6aacc,0x6a820,0x6aa6a};
    const int index=stage<3?stage:3;move_cursor=move_start=moves[index];shot_cursor=shot_start=firing[index];
    motion.phase=0x6a170;motion.vx=motion.vy=0;move_wait=shot_wait=0;shots={};
}
void Boss3::movement(){
    if(!move_wait){
        while(read_word(move_cursor)==2000){shot_cursor=shot_start=read_long(move_cursor+2);shot_wait=read_word(move_cursor+6);move_cursor+=8;}
        motion.vx=static_cast<int16_t>(read_word(move_cursor));motion.vy=static_cast<int16_t>(read_word(move_cursor+2));move_wait=read_word(move_cursor+4);move_cursor+=6;
        if(read_word(move_cursor)==1000)move_cursor=move_start;
    }
    --move_wait;
}
void Boss3::shooting(Player& p){
    while(!shot_wait){
        shot_wait=read_word(shot_cursor+10);
        for(auto& shot:shots)if(!shot.cell){shot.cell=static_cast<int16_t>(read_word(shot_cursor));shot.timer=0;shot.vx=static_cast<int32_t>(read_long(shot_cursor+2));shot.vy=static_cast<int32_t>(read_long(shot_cursor+6));break;}
        shot_cursor+=12;if(read_word(shot_cursor)==65535)shot_cursor=shot_start;
    }
    --shot_wait;
    for(auto& shot:shots){
        if(!shot.cell && !shot.timer)continue;
        if(++shot.timer==1){write(shot.cell,50);write(shot.cell+1,51);write(shot.cell+120,70);write(shot.cell+121,71);}
        else if(shot.timer==12){
            p.sound_event=0xe4;const int slot=allocate_actor();if(slot>=0){auto& a=actors[slot];a.frame=0x708ca;a.handler=0x79208;
                a.x=wrap((uint16_t(shot.cell)%120)*16+64+motion.offset_x-192);a.y=wrap((uint16_t(shot.cell)/120)*16+motion.offset_y+714);a.vx=shot.vx;a.vy=shot.vy;}
        }else if(shot.timer==15){write(shot.cell,10);write(shot.cell+1,11);write(shot.cell+120,30);write(shot.cell+121,31);shot.cell=0;shot.timer=0;}
    }
}
void Boss3::register_hit(int index,Player& p){p.sound_event=0x7e;if(hits[index]!=3){++hits[index];animation[index]=1;}set_word(p.vy,-8);hit_lock=25;}
void Boss3::hit_test(Player& p){
    if(hit_lock){--hit_lock;return;}
    if(motion.phase==0x6a052 || (uint32_t(p.vy)>>24))return;
    const uint16_t y=uint16_t(word(p.y)-motion.offset_y),x=uint16_t(word(p.x)-motion.offset_x);
    constexpr int low_y[]={1828,1540,1244,924};const int index=stage<3?stage:3;
    if(y<=low_y[index] || y>=low_y[index]+12)return;
    if(stage==0){if(x>416 && x<560)register_hit(x<464?0:x<512?1:2,p);}
    else if(stage<3){
        constexpr int left[3][3]={{416,464,512},{352,464,576},{272,464,656}};
        for(int i=0;i<3;++i)if(x>left[index][i] && x<left[index][i]+48){register_hit(i,p);return;}
    }else if(x>464 && x<512){p.sound_event=0x13e;for(int i=0;i<3;++i)register_hit(i,p);}
}
void Boss3::animate_heads(){
    if(stage<3){
        constexpr uint32_t locations[3][3]={{0xab183,0xab186,0xab189},{0xaa90f,0xaa916,0xaa91d},{0xaa099,0xaa0a6,0xaa0b3}};
        for(int i=0;i<3;++i)if(animation[i]){
            const uint32_t patch=0x921ca+i*42;
            if(animation[i]==20){animation[i]=0;stamp(patch+(hits[i]==3?28:0),grid(locations[stage][i]));}
            else{stamp(patch+14,grid(locations[stage][i]));++animation[i];}
        }
    }else if(animation[0]){
        if(animation[0]==20){stamp(0x92248,grid(0xa9745));animation[0]=0;return;}
        if(animation[0]==1){
            stamp(0x92264,grid(0xa9745));
            if(hits[0]==3){motion.phase=0x6e2ea;hits[0]=0;motion.vx=motion.vy=0;
                const int slot=allocate_actor();if(slot>=0){auto& a=actors[slot];a.handler=0x6c136;a.index=24;a.frame=0x704c0;
                    const int address=grid(0xa97bd);a.x=wrap((address%120)*16+64+motion.offset_x-176);a.y=wrap((address/120)*16+motion.offset_y+810);}
                return;
            }
        }
        ++animation[0];
    }
}
void Boss3::phase(Player& p){
    if(step_boss_wait(motion) || motion.phase==0x6e2ea)return;
    if(motion.phase==0x6a052){if(motion.visual_y==320)configure();else{motion.vy=8;target_y=320;}}
    else if(motion.phase==0x6a170){
        movement();shooting(p);hit_test(p);animate_heads();
        if(p.fire_edge)hits.fill(3);
        completed=stage*9+hits[0]+hits[1]+hits[2];
        if(hits[0]==3 && hits[1]==3 && hits[2]==3){p.sound_event=0xf0;motion.phase=0x6a1f6;motion.vx=motion.vy=0;target_y=wrap(target_y-288);++stage;}
    }else if(motion.phase==0x6a1f6){
        motion.vx=motion.visual_x>-166?-1:1;
        if(motion.visual_x==-166){motion.phase=0x6a236;motion.vx=motion.vy=0;}
    }else if(motion.phase==0x6a236){
        motion.vy=-4;
        if(motion.visual_y<target_y){motion.visual_y=target_y;motion.vy=0;motion.phase=0x6a170;hits.fill(0);animation.fill(0);configure();}
    }
}
void Boss3::step(Player& p,Level& collision,const Assets& assets){
    ++clock;
    for(auto& a:actors){
        if(a.handler==0x6c21c)a.x=wrap((actor_camera.hs&~15)+a.base_x);
        else if(a.handler==0x79208){
            WalkerShot shot;shot.x=static_cast<int32_t>((uint32_t(uint16_t(a.x))<<16)|a.fraction_x);shot.y=static_cast<int32_t>((uint32_t(uint16_t(a.y))<<16)|a.fraction_y);
            shot.frame=a.frame;shot.handler=a.handler;shot.flags=a.flags;shot.index=a.index;shot.delay=a.delay;shot.vx=a.vx;shot.vy=a.vy;
            step_walker_shot(shot,p,assets,collision,random,clock,portal.mode?1:0);
            if(!shot.active)a={};else{a.x=word(shot.x);a.y=word(shot.y);a.fraction_x=uint32_t(shot.x)&65535;a.fraction_y=uint32_t(shot.y)&65535;a.frame=shot.frame;a.flags=shot.flags;a.index=shot.index;a.delay=shot.delay;a.vx=shot.vx;a.vy=shot.vy;}
        }else if(a.handler==0x6c136){a.y=wrap(a.y-2);if(!--a.index){a.handler=0x77bde;exit_open=true;gate_x=a.x;gate_y=a.y;}}
        else if(a.handler==0x77bde){const auto gate=step_gate(a.x,a.y,word(p.x),word(p.y),clock,bool(a.flags&0x80000000),false,false);a.y=gate.y;gate_y=a.y;}
    }
    advance_boss_offsets(motion);phase(p);enforce_boss_damage(p);step_portal_and_exit(p);
}
}
