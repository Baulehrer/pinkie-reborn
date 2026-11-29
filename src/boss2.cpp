#include "original_data.hpp"
#include "boss2.hpp"
#include "contacts.hpp"
#include "gate.hpp"
namespace pinkie {
namespace {
#include "boss2_data.inc"
int word(int32_t n){return static_cast<int16_t>(uint32_t(n)>>16);}
int wrap(int n){return static_cast<int16_t>(n);}
void set_word(int32_t& n,int v){n=static_cast<int32_t>((uint32_t(uint16_t(v))<<16)|(uint32_t(n)&65535));}
void move_axis(int& position,uint16_t& fraction,int32_t velocity){const uint32_t n=(uint32_t(uint16_t(position))<<16)|fraction;const uint32_t moved=n+uint32_t(velocity);position=static_cast<int16_t>(moved>>16);fraction=moved&65535;}
int cell(const Assets& a,const Level& l,int x,int y){const int col=(uint16_t(x)>>4)-4,row=uint16_t(y)>>4;if(col<0 || col>=l.w || row>=l.h)return 0;return a.collision_flags(l.ids[row*l.w+col]);}
}
int Boss2::allocate_actor(){const int slot=allocate();if(slot>=0)actors[slot].flags=0x80000000;return slot;}
void Boss2::write(int address,uint8_t value){const int row=address/120,col=address%120;if(row>=0 && row<visual.h && col>=0 && col<visual.w)visual.ids[row*visual.w+col]=value;}
void Boss2::stamp(uint32_t resource,int destination){for(const auto& patch:patches)if(patch.resource==resource){for(int row=0;row<patch.h;++row)for(int col=0;col<patch.w;++col)write(destination+row*120+col,patch.ids[row*patch.w+col]);return;}}
void Boss2::stamp_pose(){stamp(pose,51*120+34);}
void Boss2::wait(uint32_t next,uint16_t delay){motion.phase=0x6c230;motion.next_phase=next;motion.delay=delay;}
void Boss2::start(const Assets& assets,Player& player,bool intro,OriginalRandom seed){
    *this={};random=seed;const auto* arena=assets.boss_arena();if(!arena || arena->section!=2)return;
    active=true;motion=boss_motion(*arena);visual=*assets.level_at(0);
    for(int i=0;i<7;++i){const int slot=allocate_actor();auto& a=actors[slot];a.frame=0x6ecc6;a.handler=0x6c21c;a.x=a.base_x=64+i*48;a.y=944;}
    for(const auto& position:platform_positions){const int slot=allocate_actor();auto& a=actors[slot];a.frame=0x707c2;a.x=position[0];a.y=position[1];}
    if(intro){portal.begin_entry({1,arena->portal_x,arena->portal_y,{}},player,parked);portal.on_foot_entry=true;player.portal_view_x=word(player.x);player.portal_view_y=word(player.y);}
    actor_camera=boss_actor_camera(word(player.x));actor_camera.vs=boss_vertical_camera(word(player.y));
}
void Boss2::prepare(const Player& p,const Assets& assets){
    prepare_background(true);
    actor_camera=boss_actor_camera(word(p.x));actor_camera.vs=boss_vertical_camera(word(p.y));
    for(auto& a:actors){if(const auto* frame=assets.frame_at(a.frame)){
        const int x=a.x+frame->x_offset-actor_camera.hs-camera_shake.offset-64,y=a.y+frame->y_offset-actor_camera.vs;
        if(x<320 && x+frame->width>0 && y<192 && y+frame->height>0)a.flags|=0x80000000;else a.flags&=~0x80000000u;
    }}
}
void Boss2::horizontal_limit(){const auto x=uint16_t(motion.visual_x);if(x<0xffc8 && x>0xfe98)return;motion.visual_x=wrap(motion.visual_x-motion.vx);motion.vx=0;direction=wrap(direction^0xffff);}
void Boss2::stretch_pause(){if((extension&3)!=2)return;resume_phase=motion.phase;wait(0x69c34,25);stamp(0x92118,anchor+360);spread=0;}
void Boss2::arms(bool retract){
    const int left=anchor+360-(uint16_t(spread)>>1),right=anchor+360+8+((uint16_t(spread)-1)>>1);
    stamp((spread&1)?0x9213c:0x92148,left);
    if(spread>2 && (spread&1)){
        const int start=retract?left-1:left+3;write(start,0);write(start+120,retract?0:149);write(start+240,0);
    }
    stamp((spread&1)?0x92156:0x92162,right);
    if(spread>2 && (spread&1)){
        const int start=right+(retract?3:-1);write(start,0);write(start+120,retract?0:149);write(start+240,0);
    }
}
void Boss2::phase(Player& p){
    if(step_boss_wait(motion) || motion.phase==0x6e2ea)return;
    switch(motion.phase){
    case 0x69822:
        if(!health){motion.phase=0x6965c;motion.vx=motion.vy=0;break;}
        stamp_pose();
        if(pose==0x9206e){wait(0x698d4,25);target_y=wrap(motion.visual_y+21);break;}
        {int delta=0;uint32_t next=0x91fba;if(pose!=0x91f60){delta=11;next=0x92014;if(pose!=0x91fba){delta=10;next=0x9206e;}}pose=next;motion.visual_y=wrap(motion.visual_y-delta);stamp_pose();wait(0x69822,3);}break;
    case 0x698d4:motion.vx=direction?-1:1;travel=(random.next()&15)+2;motion.phase=0x69914;p.sound_event=0x13e;[[fallthrough]];
    case 0x69914:horizontal_limit();pose=0x91fba;stamp_pose();motion.vy=16;if(!--travel)motion.phase=0x69946;break;
    case 0x69946:
        horizontal_limit();if(!motion.vy){pose=0x91f60;stamp_pose();}
        if(motion.visual_y>=target_y){if(motion.vy!=-16)--motion.vy;break;}
        if(word(p.y)>880 && word(p.y)<928 && wrap(word(p.x)-motion.offset_x)>440 && wrap(word(p.x)-motion.offset_x)<536)request_player_damage(p);
        p.sound_event=0x138;wait(0x69a3e,6);motion.visual_y=target_y;motion.vy=0;camera_shake.remaining=25;pose=0x92170;stamp_pose();motion.visual_y=wrap(motion.visual_y-11);
        if(!health){motion.phase=0x6965c;motion.vx=motion.vy=0;}else if(motion.vx)motion.vx=0;else motion.next_phase=0x69aac;break;
    case 0x69a3e:wait(0x69822,12);pose=0x91f60;stamp_pose();motion.visual_y=wrap(motion.visual_y+11);break;
    case 0x69aac:motion.visual_y=wrap(motion.visual_y+11);pose=0x91f60;stamp_pose();wait(0x69ae0,12);break;
    case 0x69ae0:anchor=49*120+34;stamp(0x920c8,anchor);for(int col=38;col<41;++col)write(55*120+col,220+col-38);extension=0;motion.phase=0x69b22;break;
    case 0x69b22:
        if(++extension==40){motion.phase=0x69b6c;break;}
        anchor-=120;stamp(0x920c8,anchor);if(health)stretch_pause();break;
    case 0x69b6c:
        if(!--extension){pose=0x91f60;stamp_pose();anchor=50*120+34;motion.phase=0x69822;for(int col=38;col<41;++col)write(50*120+col,0);break;}
        anchor+=120;stamp(0x920c8,anchor);if(health)stretch_pause();break;
    case 0x69c34:if(spread==24){motion.phase=0x69d28;break;}if(!spread)p.sound_event=0x144;++spread;arms(false);break;
    case 0x69d28:
        if(spread==2){spread=0;motion.phase=resume_phase;stamp(0x92118,anchor+360);for(int delta:{359,479,599,371,491,611})write(anchor+delta,0);break;}
        --spread;arms(true);break;
    case 0x6965c:
        if(!animation){const int slot=allocate_actor();if(slot>=0){auto& a=actors[slot];a.frame=0x707ee;a.handler=0x696b0;a.x=wrap(motion.offset_x+488);a.y=wrap(motion.offset_y+814);a.vx=-3*kOne;a.vy=-8*kOne;}motion.phase=0x6e2ea;}break;
    case 0x6972e:
        mouth=0;{const int slot=allocate_actor();if(slot>=0){auto& a=actors[slot];a.frame=0x70804;a.handler=0x697a4;a.x=wrap(motion.offset_x+488);a.y=wrap(motion.offset_y+814);a.vy=-8*kOne;a.base_x=160;a.target=880;}}p.sound_event=0xe4;motion.phase=0x6e2ea;break;
    default:break;
    }
}
void Boss2::head(Player& p){
    head_y=wrap((anchor/120)*16-800);motion.offset_y=wrap(-motion.visual_y);
    contact_y=wrap(word(p.y)-784-motion.offset_y-head_y);
    if(uint16_t(contact_y)<24 && uint16_t(word(p.x)-472-motion.offset_x)<32 && !(uint32_t(p.vy)>>24) && !animation && health){--health;set_word(p.vy,-16);animation=1;p.sound_event=0x7e;completed=3-health;}
    if(!animation && spread && contact_y>32 && contact_y<112){
        const int left=wrap(word(p.x)-motion.offset_x+(spread<<3));contact_x=left;
        if(!(left>416 && left<464)){contact_x=wrap(word(p.x)-motion.offset_x-(spread<<3));if(contact_x>512 && contact_x<560)request_player_damage(p);}else request_player_damage(p);
    }
    int value=mouth;const int at=anchor+124;write(at,value++);write(at+1,value++);write(at+2,value);value+=18;write(at+120,value++);write(at+121,value++);write(at+122,value);
    if(!(clock&1) && animation){if(hit_animation[animation]==255)animation=0;else{mouth=hit_animation[animation];++animation;}}
}
void Boss2::step(Player& p,Level& collision,const Assets& assets){
    ++clock;
    for(auto& a:actors){
        if(a.handler==0x6c21c)a.x=wrap((actor_camera.hs&~15)+a.base_x);
        else if(a.handler==0x696b0){if(a.flags&0x80000000){p.sound_event=0xe4;a.handler=0x75926;const int slot=allocate_actor();if(slot>=0){auto& b=actors[slot];b.frame=0x707d8;b.handler=0x75926;b.x=wrap(motion.offset_x+504);b.y=wrap(motion.offset_y+814);b.vx=3*kOne;b.vy=-8*kOne;}mouth=216;wait(0x6972e,50);}}
        else if(a.handler==0x75926){move_axis(a.x,a.fraction_x,a.vx);a.vy=word(a.vy)==8?8*kOne:static_cast<int32_t>(uint32_t(a.vy)+0x8000);move_axis(a.y,a.fraction_y,a.vy);if(!(a.flags&0x80000000))a={};}
        else if(a.handler==0x697a4){
            a.flags&=~0x60000000u;a.vy=word(a.vy)==8?8*kOne:static_cast<int32_t>(uint32_t(a.vy)+kOne);move_axis(a.y,a.fraction_y,a.vy);
            const int row=(uint16_t(a.y+34)>>4);
            if(!(uint32_t(a.vy)>>24))for(int r:{row,row-1}){
                const int col=(uint16_t(a.x+16)>>4)-4;
                if(col<0 || col>=collision.w || r<0 || r>=collision.h)continue;
                const auto* profile=assets.slope(assets.tile_class(collision.ids[r*collision.w+col]));if(!profile)continue;
                const int h=profile->height[uint16_t(a.x)&15];if(h==255)continue;const int surface=r*16+h;
                if(uint16_t(a.y+35-surface)<18){a.y=wrap(surface-32);a.vy=kOne;a.flags|=0x60000000;}
            }
            if(!(a.flags&0x20000000) && (cell(assets,collision,a.x+8,a.y+32) || cell(assets,collision,a.x+23,a.y+32))){a.y&=~15;a.vy=0;a.flags|=0x40000000;}
            const int sign=(a.flags&1)?1:-1;a.vx=static_cast<int32_t>(uint32_t(a.vx)+uint32_t(sign*kOne));int32_t speed=sign<0?static_cast<int32_t>(0u-uint32_t(a.vx)):a.vx;if(word(speed)==8 || word(speed)==9)speed=8*kOne;a.vx=sign<0?static_cast<int32_t>(0u-uint32_t(speed)):speed;move_axis(a.x,a.fraction_x,a.vx);
            if(a.vx<0 && a.x<a.base_x)a.flags|=1;else if(a.vx>=0 && a.x>a.target)a.flags&=~1u;
            a.frame=((a.flags&1)?0x70830:0x70804)+(a.index/4)*22;if(a.delay)--a.delay;else{a.delay=2;a.index=(a.index+4)%8;}
            if(!(p.flags&0x40000000) && !(uint32_t(p.vy)>>24) && contact(p,a.x,a.y,clock,0)){
                p.sound_event=0x7e;const int slot=allocate_actor();if(slot>=0){actors[slot].frame=0x700f8;actors[slot].handler=0x76d62;actors[slot].x=wrap(a.x-1);actors[slot].y=a.y;}
                a.handler=0x6c136;a.index=24;a.frame=0x704c0;a.y=wrap(a.y+64);
            }
        }else if(a.handler==0x6c136){a.y=wrap(a.y-2);if(!--a.index){a.handler=0x77bde;a.frame=0x704c0;exit_open=true;gate_x=a.x;gate_y=a.y;}}
        else if(a.handler==0x77bde){const auto gate=step_gate(a.x,a.y,word(p.x),word(p.y),clock,true,false,false);a.y=gate.y;gate_y=a.y;}
        else if(a.handler==0x76d62 && !(clock&1)){a.frame+=22;if(a.frame==0x70150)a={};}
    }
    advance_boss_offsets(motion);phase(p);head(p);step_portal_and_exit(p);
}
}
