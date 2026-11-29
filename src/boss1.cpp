#include "original_data.hpp"
#include "boss1.hpp"
#include "contacts.hpp"
#include "gate.hpp"
namespace pinkie {
namespace {
#include "boss1_data.inc"
int word(int32_t n){return static_cast<int16_t>(uint32_t(n)>>16);}
void set_word(int32_t& n,int v){n=static_cast<int32_t>((uint32_t(uint16_t(v))<<16)|(uint32_t(n)&65535));}
int wrap(int n){return static_cast<int16_t>(n);}
constexpr int eye_x[]={0,2,4,6,8,10,12,14,16,18,20};
constexpr int eye_y[]={0,2,3,4,4,4,4,4,3,2,0};
constexpr int wave[]={2,5,7,8,10,11,11,12,13,13,14,14,14,15,15,15,15,15,15,14,14,14,13,13,12,11,11,10,8,7,5,2};
}
int Boss1::allocate(){for(size_t i=0;i<actors.size();++i)if(actors[i].frame==0x6eca6){actors[i]={};return static_cast<int>(i);}return -1;}
void Boss1::set_pose(int pose){
    if(visual.w<45 || visual.h<27)return;
    for(int row=0;row<13;++row)for(int col=0;col<10;++col)visual.ids[(row+14)*visual.w+col+35]=poses[pose][row*10+col];
}
void Boss1::start(const Assets& assets,Player& player,bool intro,OriginalRandom seed){
    *this={};random=seed;const auto* arena=assets.boss_arena();if(!arena || arena->section!=1)return;
    active=true;motion=boss_motion(*arena);visual=*assets.level_at(0);set_pose(0);
    auto add=[&](uint32_t frame,uint32_t handler,int x,int y){const int slot=allocate();auto& a=actors[slot];a.frame=frame;a.handler=handler;a.x=a.base_x=x;a.y=a.base_y=y;};
    add(0x704ec,0x68e6c,508,276);add(0x704ec,0x68eea,539,276);
    for(int i=0;i<7;++i)add(0x6ecc6,0x6c21c,64+i*48,208);
    add(0x6f63a,0x68eec,416,170);add(0x6f650,0x68eec,448,170);
    add(0x6f63a,0x68f08,596,170);add(0x6f650,0x68f08,628,170);
    for(int i=0;i<4;++i){add(0x704d6,0x68cae,489+i*17,1308);actors[13+i].target=896+i*16;}
    if(intro){portal.begin_entry({1,arena->portal_x,arena->portal_y,{}},player,parked);portal.on_foot_entry=true;player.portal_view_x=word(player.x);player.portal_view_y=word(player.y);}
    actor_camera=boss_actor_camera(word(player.x));prepare(player);
}
void Boss1::prepare(const Player& player){
    prepare_background(false);
    actor_camera=boss_actor_camera(word(player.x));
}
void Boss1::prepare_background(bool vertical){
    background_camera=viewport_camera(motion.visual_x+actor_camera.hs+566,motion.visual_y+(vertical?actor_camera.vs+79:0),visual.w,visual.h);
    camera_shake.apply(background_camera,random);
}
void Boss1::phase(Player& p){
    if(motion.phase==0x68fe8){
        if(static_cast<int16_t>(clock)>128){motion.vy=0;if(motion.visual_y==306){motion.phase=0x69028;clock=545;}else motion.vy=2;}
    }else if(motion.phase==0x690be){motion.vy=0;if(motion.visual_y==210)motion.phase=0x6e2ea;else motion.vy=-2;
    }else if(motion.phase==0x69028){
        const unsigned time=clock&511;
        if(time<246){
            motion.vy=0;
            if(time==50 || time==52){motion.vy=8;set_pose(time==50?1:2);if(time==50)for(int i=13;i<17;++i)if(actors[i].handler==0x68cae)actors[i].y=wrap(actors[i].y-1000);}
            if(time>96 && time<103)motion.vy=-16;
            if(time==103){p.sound_event=0x132;camera_shake.remaining=25;}
            if(time>126 && time<139)motion.vy=8;
            if(time==226){motion.vy=-8;set_pose(1);}
            if(time==228){motion.vy=-8;set_pose(0);for(int i=13;i<17;++i)if(actors[i].handler==0x68cae)actors[i].y=wrap(actors[i].y+1000);}
        }
        if(motion.vy==-16 && uint16_t(word(p.y)-motion.offset_y)>288 && uint16_t(word(p.y)-motion.offset_y)<336 && wrap(word(p.x)-motion.offset_x)>470 && wrap(word(p.x)-motion.offset_x)<580)request_player_damage(p);
        motion.vx=0;
        if(time>246){
            if(!(clock&7)){const int slot=allocate();if(slot>=0){auto& a=actors[slot];a.frame=0x700a0;a.handler=0x6c298;const int value=random.next();a.x=wrap(word(p.x)-192+value+value/2);}}
            motion.vx=(clock&1024)?1:-1;
        }
    }
}
void Boss1::step(Player& p,Level& collision){
    ++clock;
    for(size_t index=0;index<actors.size();++index){
        auto& a=actors[index];
        if(a.handler==0x77bde){const auto gate=step_gate(a.x,a.y,word(p.x),word(p.y),clock,true,false,false);a.y=gate.y;gate_y=a.y;}
        else if(a.handler==0x6c21c)a.x=wrap((actor_camera.hs&~15)+a.base_x);
        else if(a.handler==0x68e6c){
            a.base_x=wrap(a.base_x-motion.vx);a.base_y=wrap(a.base_y-motion.vy);
            const int glance=wrap(word(p.x)-30-motion.offset_x);int i=0;while(i<10 && glance>=360+i*30)++i;
            a.x=wrap(a.base_x+eye_x[i]);a.y=wrap(a.base_y+eye_y[i]);actors[1].x=wrap(a.x+31);actors[1].y=a.y;
        }else if(a.handler==0x68cae){
            a.x=wrap(a.base_x-motion.vx);a.y=wrap(a.y-motion.vy);a.base_x=a.x;
            if(a.shake){--a.shake;a.x=wrap(a.x+(random.next()&3)-1);}
            if(a.y==98 && (uint32_t(p.vy)>>24) && uint16_t(word(p.y)-a.y)<16 && uint16_t(word(p.x)-a.x)<18){
                set_word(p.vy,3);p.jump_ticks=0;p.sound_event=0x90;
                if(++a.hits==3){p.sound_event=0xe4;a.handler=0x68d64;}else a.shake=12;
            }
        }else if(a.handler==0x68d64){
            if(a.target>a.x)a.x=wrap(a.x+8);
            else{
                a.handler=0x6e2ea;
                if(++completed==4){for(int i=13;i<17;++i)actors[i].handler=0x68dd4;motion.phase=0x690be;motion.vx=motion.vy=0;}
            }
        }else if(a.handler==0x68dd4){
            if(a.y!=160)a.y=wrap(a.y+1);
            else{a.handler=0x6e2ea;if(index==13){
                for(int col=53;col<57;++col)if(collision.w>col && collision.h>10)collision.ids[10*collision.w+col]=1;
                const int slot=allocate();if(slot>=0){actors[slot].frame=0x704c0;actors[slot].handler=0x77bde;actors[slot].x=wrap(a.x+24);actors[slot].y=wrap(a.y-16);}
                exit_open=true;gate_x=wrap(a.x+24);gate_y=wrap(a.y-16);
            }}
        }else if(a.handler==0x68eec || a.handler==0x68f08 || a.handler==0x68f68){
            if(a.handler!=0x68f68 && bool(clock&32)==(a.handler==0x68eec)){
                a.x=wrap(a.x-2*motion.vx);
                if(!(clock&31)){p.sound_event=0x138;if(motion.phase==0x6e2ea)a.handler=0x68f68;}
                a.y=170-wave[clock&31];
            }
            if(a.frame==0x6f63a && uint16_t(word(p.y)+16-a.y)<64 && uint16_t(word(p.x)+22-a.x)<76)request_player_damage(p);
        }else if(a.handler==0x6c298){
            const int dx=wrap(a.x-motion.offset_x);
            bool release=dx>450 && dx<600 && a.y>=40;
            if(!release && contact(p,a.x,a.y,clock,0,ContactBox::Small32)){request_player_damage(p);release=true;}
            if(!release){
                if(!(clock&3)){const int slot=allocate();if(slot>=0){actors[slot].frame=0x700f8;actors[slot].handler=0x76d62;actors[slot].x=a.x;actors[slot].y=a.y;}}
                a.y=wrap(a.y+12);release=a.y>200;
            }
            if(release)a={};
        }else if(a.handler==0x76d62 && !(clock&1)){a.frame+=22;if(a.frame==0x70150)a={};}
    }
    advance_boss_offsets(motion);phase(p);
    step_portal_and_exit(p);
}
void Boss1::step_portal_and_exit(Player& p){
    portal.step(p,parked,clock);
    if(exit_open && !exit_timer && !finished && !portal.mode){
        const auto gate=step_gate(gate_x,gate_y,word(p.x),word(p.y),clock,true,p.down_held,p.fire_edge);gate_y=gate.y;
        if(gate.enter){portal.begin_exit(gate_y,p,parked);exit_timer=100;clock=1;}
    }
    if(exit_timer && !--exit_timer)finished=true;
}
}
