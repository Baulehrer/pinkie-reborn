#include "original_data.hpp"
#include "boss5.hpp"
#include "walker.hpp"
#include "gate.hpp"
namespace pinkie {
namespace {
#include "boss5_data.inc"
uint16_t word_at(const uint8_t* data,size_t i){return uint16_t(data[i])<<8|data[i+1];}
uint32_t long_at(const uint8_t* data,size_t i){return uint32_t(word_at(data,i))<<16|word_at(data,i+2);}
int word(int32_t n){return static_cast<int16_t>(uint32_t(n)>>16);}
int wrap(int n){return static_cast<int16_t>(n);}
void set_word(int32_t& n,int v){n=static_cast<int32_t>((uint32_t(uint16_t(v))<<16)|(uint32_t(n)&65535));}
}
void Boss5::write(int address,uint8_t value){const int row=address/120,col=address%120;if(row>=0 && row<visual.h && col>=0 && col<visual.w)visual.ids[row*visual.w+col]=value;}
uint8_t Boss5::read(int address) const {const int row=address/120,col=address%120;return row>=0 && row<visual.h && col>=0 && col<visual.w?visual.ids[row*visual.w+col]:0;}
void Boss5::stamp(uint32_t resource,int destination){for(const auto& patch:patches)if(patch.resource==resource){for(int row=0;row<patch.h;++row)for(int col=0;col<patch.w;++col)write(destination+row*120+col,patch.ids[row*patch.w+col]);return;}}
void Boss5::start(const Assets& assets,Player& p,bool intro,OriginalRandom seed){
    *this={};random=seed;const auto* arena=assets.boss_arena();if(!arena || arena->section!=5)return;
    active=true;motion=boss_motion(*arena);visual=*assets.level_at(0);pose=0x9247e;
    for(int i=0;i<7;++i){const int slot=allocate_actor();auto& a=actors[slot];a.frame=0x6ecc6;a.handler=0x6c21c;a.x=a.base_x=64+i*48;a.y=944;}
    for(const auto& position:platform_positions){const int slot=allocate_actor();auto& a=actors[slot];a.frame=0x70d42;a.x=position[0];a.y=position[1];}
    if(intro){portal.begin_entry({1,arena->portal_x,arena->portal_y,{}},p,parked);portal.on_foot_entry=true;p.portal_view_x=word(p.x);p.portal_view_y=word(p.y);}
    actor_camera=boss_actor_camera(word(p.x));actor_camera.vs=boss_vertical_camera(word(p.y));
}
bool Boss5::animate(Player& p){
    bool end=false;
    if(!animation_wait){
        if(long_at(animation_data,animation_cursor-0x6beaa)==0xffffffff)end=true;
        else{
            animation_wait=animation_period;animation_cursor+=4;
            for(;;){
                const size_t i=animation_cursor-0x6beaa;const uint32_t value=long_at(animation_data,i);
                if(value==0xffffffff){end=true;break;}
                const int16_t command=static_cast<int16_t>(value>>16);
                if(command==-200){animation_cell=value&65535;animation_cursor+=4;continue;}
                if(command==-300){animation_period=value&255;animation_cursor+=4;continue;}
                p.sound_event=value==0x92c48?0x96:0x150;stamp(value,animation_cell);break;
            }
        }
    }
    --animation_wait;return end;
}
void Boss5::flash(){animation_cursor=0x6bfc6;animation_wait=0;animation_period=3;motion.phase=0x6b764;motion.next_phase=0x6b77e;motion.vx=0;}
void Boss5::float_motion(){
    const int value=bob[bob_index&31];motion.visual_y=wrap(-16-value);motion.offset_y=wrap(16+value);++bob_index;
    if(motion.offset_x<-337)motion.vx=-2;
    if(motion.offset_x>349)motion.vx=2;
    --pause;
    if(pause==50){saved_vx=motion.vx;motion.vx=0;}
    if(pause==1){pause=(random.next()&127)+100;motion.vx=saved_vx;}
}
void Boss5::shoot(Player& p){
    while(!shot_wait){
        const size_t i=shot_index;shot_wait=word_at(firing_data,i+10);shot_index+=12;if(word_at(firing_data,shot_index)==65535)shot_index=0;
        for(auto& shot:shots)if(!shot.cell){shot.cell=static_cast<int16_t>(word_at(firing_data,i));shot.state=0;shot.vx=static_cast<int32_t>(long_at(firing_data,i+2));shot.vy=static_cast<int32_t>(long_at(firing_data,i+6));break;}
    }
    --shot_wait;if(!(clock&1))return;
    for(auto& shot:shots){
        if(!shot.cell)continue;
        if(!shot.state){write(shot.cell,11);shot.state=1;}
        else if(shot.state==1){const uint8_t value=read(shot.cell)-1;write(shot.cell,value);if(value==8)shot.state=2;}
        else if(shot.state==2){const uint8_t value=read(shot.cell)+1;write(shot.cell,value);if(value==11)shot.state=3;}
        else{
            const int cell=shot.cell;shot.cell=0;p.sound_event=0xe4;const int slot=allocate_actor();
            if(slot>=0){auto& a=actors[slot];a.frame=0x70938;a.handler=0x6bd24;a.x=wrap((uint16_t(cell)%120)*16+64+motion.offset_x-172);a.y=wrap((uint16_t(cell)/120)*16+motion.offset_y);a.vx=shot.vx;set_word(a.vx,word(a.vx)-motion.vx);a.vy=shot.vy;}
        }
    }
}
void Boss5::spin_damage(Player& p){if(uint16_t(word(p.x)-480-motion.offset_x)<96 && uint16_t(word(p.y)-928-motion.offset_y)<112)request_player_damage(p);}
void Boss5::phase(Player& p){
    if(step_boss_wait(motion) || motion.phase==0x6e2ea)return;
    switch(motion.phase){
    case 0x6b6fe:animation_cursor=0x6beaa;animation_wait=0;animation_period=3;motion.phase=0x6b764;motion.next_phase=0x6b9c4;break;
    case 0x6b764:if(animate(p))motion.phase=motion.next_phase;break;
    case 0x6b9c4:{const int value=random.next();pause=(value&127)+100;motion.vx=(value&1)?2:-2;motion.phase=0x6ba1a;shot_wait=50;shot_index=0;}break;
    case 0x6ba1a:
        float_motion();shoot(p);
        if(!(p.flags&0x40000000) && !(uint32_t(p.vy)>>24) && uint16_t(word(p.x)-496-motion.offset_x)<64 && uint16_t(word(p.y)-752-motion.offset_y)<16){
            set_word(p.vy,-12);++hits;completed=hits;
            if(hits==5){const int slot=allocate_actor();if(slot>=0){auto& a=actors[slot];a.frame=0x704c0;a.handler=0x6c110;a.x=wrap(motion.offset_x+496);a.y=wrap(motion.offset_y+752);a.vy=-8*kOne;}motion.phase=0x6c0e2;motion.vy=0;}
            else{p.sound_event=0x7e;flash();}
        }
        break;
    case 0x6b77e:pose=0x92abe;motion.phase=0x6b7bc;motion.next_phase=0x6b808;spin_wait=100;stamp(pose,0xaaa7c-0xa8fa0);shots={};break;
    case 0x6b7bc:
        motion.vx=motion.vy=0;motion.visual_x=wrap(motion.visual_x+((clock&2)?-1:1));if(!--spin_wait)motion.phase=motion.next_phase;bounce_timer=750;break;
    case 0x6b808:p.sound_event=0x156;motion.vy=12;motion.offset_y=0;motion.vx=0;motion.phase=0x6b82e;[[fallthrough]];
    case 0x6b82e:
        spin_damage(p);stamp(pose,0xaaa7c-0xa8fa0);if(!(clock&3)){pose+=66;if(pose==0x92bc6)pose=0x92abe;}
        if((uint16_t(motion.vy)>>8) && motion.offset_y>=-96){
            if(!bounce_timer && motion.offset_x>-337 && motion.offset_x<=349){motion.phase=0x6b98e;break;}
            motion.vy=8;camera_shake.remaining=12;p.sound_event=0x156;motion.vx=(random.next()&1)?5:-5;
        }
        if(motion.vy!=-6 && !(clock&3))--motion.vy;
        if(motion.offset_x<-416)motion.vx=-5;
        if(motion.offset_x>432)motion.vx=5;
        if(bounce_timer)--bounce_timer;
        break;
    case 0x6b98e:
        if(motion.offset_y>-8){motion.vx=motion.vy=0;motion.next_phase=0x6b6fe;motion.phase=0x6b7bc;spin_wait=100;}
        break;
    case 0x6c0e2:if(motion.vy==-32){motion.phase=0x6e2ea;motion.vx=motion.vy=0;}else --motion.vy;break;
    default:break;
    }
}
void Boss5::step(Player& p,Level& collision,const Assets& assets){
    ++clock;
    for(auto& a:actors){
        if(a.handler==0x6c21c)a.x=wrap((actor_camera.hs&~15)+a.base_x);
        else if(a.handler==0x6bd24){
            a.flags|=0x80000000;if(a.y>914){a={};continue;}
            a.vy=word(a.vy)==6?6*kOne:static_cast<int32_t>(uint32_t(a.vy)+0xc000);
            WalkerShot shot;shot.x=static_cast<int32_t>((uint32_t(uint16_t(a.x))<<16)|a.fraction_x);shot.y=static_cast<int32_t>((uint32_t(uint16_t(a.y))<<16)|a.fraction_y);shot.frame=a.frame;shot.handler=0x79254;shot.flags=a.flags;shot.vx=a.vx;shot.vy=a.vy;
            step_walker_shot(shot,p,assets,collision,random,clock,portal.mode?1:0);
            if(!shot.active)a={};else{a.x=word(shot.x);a.y=word(shot.y);a.fraction_x=uint32_t(shot.x)&65535;a.fraction_y=uint32_t(shot.y)&65535;a.flags=shot.flags;a.vx=shot.vx;a.vy=shot.vy;}
        }else if(a.handler==0x6c110){
            if(a.y>=928){a.handler=0x77bde;exit_open=true;gate_x=a.x;gate_y=a.y;}
            else{a.vy=word(a.vy)==6?6*kOne:static_cast<int32_t>(uint32_t(a.vy)+0x8000);const uint32_t y=(uint32_t(uint16_t(a.y))<<16)|a.fraction_y;const uint32_t moved=y+uint32_t(a.vy);a.y=static_cast<int16_t>(moved>>16);a.fraction_y=moved&65535;}
        }else if(a.handler==0x77bde){const auto gate=step_gate(a.x,a.y,word(p.x),word(p.y),clock,bool(a.flags&0x80000000),false,false);a.y=gate.y;gate_y=a.y;}
    }
    advance_boss_offsets(motion);phase(p);
    enforce_boss_damage(p);
    step_portal_and_exit(p);
}
}
