#include "ending.hpp"
#include "contacts.hpp"
namespace pinkie {
namespace {
int word(int32_t n){return static_cast<int16_t>(uint32_t(n)>>16);}
void high(int32_t& n,int value){n=static_cast<int32_t>((uint32_t(uint16_t(value))<<16)|(uint32_t(n)&65535));}
int32_t add(int32_t a,int32_t b){return static_cast<int32_t>(uint32_t(a)+uint32_t(b));}
}
void Ending::start(const Assets& assets,Player& p,OriginalRandom seed){
    *this={};random=seed;const auto* level=assets.level("ENDGAME");if(!level || level->objects.empty() || level->objects.front().type!=1)return;
    active=true;visual=*assets.level("ENDGAME");
    const auto& marker=visual.objects.front();init_vehicle(parked,marker,0);parked.handler=0x6e2ea;parked.body_frame=0x6eca6;
    portal.begin_entry(marker,p,parked);actor_camera=background_camera=viewport_camera(word(parked.x),word(parked.y),visual.w,visual.h);
}
void Ending::step(const Assets& assets,Level& collision,Player& p,const InputState& input){
    p.sound_event=0;p.physics_tick=clock+1;p.joystick=(input.fire?0:0x80)|(input.jump?1:0)|(input.down?2:0)|(input.left?4:0)|(input.right?8:0);
    actor_camera=viewport_camera(word(parked.x),word(parked.y),visual.w,visual.h);
    // Original 0x6c70c pins the next frame's vertical camera target to 50.
    if(!first_frame)actor_camera.vs=0;
    first_frame=false;background_camera=actor_camera;
    for(auto& a:actors)if(const auto* f=assets.frame_at(a.frame)){
        const int x=a.x+f->x_offset-actor_camera.hs-64,y=a.y+f->y_offset-actor_camera.vs;
        if(x<320 && x+f->width>0 && y<192 && y+f->height>0)a.flags|=0x80000000;else a.flags&=~0x80000000u;
    }
    // Player slot precedes the vehicle and generic slots in the original pass.
    if(player_phase==0x6c482){
        select_player_frame(p);step_player_vertical(p,assets,collision,input,&parked);
        if(p.flags&0x40000000){player_phase=0x6c4b2;counter=75;}
    }else if(player_phase==0x6c4b2){
        p.frame_address=(clock&8)?0x6ef44:0x6ef70;
        if(!--counter){portal.begin_exit(word(p.y)+16,p,parked);player_phase=vehicle_phase=0x6e2ea;exit_timer=100;clock=0;}
    }
    // Original caller 0x6c698: player, portal rays, vehicle, generic pool, flap.
    portal.step(p,parked,clock);
    if(exit_timer && p.frame_address==0x6eca6){parked.active=false;parked.body_frame=parked.wheel_frame=parked.lower_frame=parked.flap_frame=0x6eca6;parked.flap_handler=0x6e2ea;}
    if(parked.handler==0x74006){parked.handler=vehicle_phase=0x6c32e;counter=0;}
    if(vehicle_phase!=0x6e2ea){
        if(vehicle_phase!=0x6c3a6 && (vehicle_phase!=0x6c348 || (clock&1))){
            if(vehicle_phase==0x6c348)++parked.charge;
            select_shop_vehicle_pose(parked,p,p.joystick);idle_random_visit(random,clock,false,0);
        }
        switch(vehicle_phase){
        case 0x6c32e:if(!portal.mode)vehicle_phase=0x6c348;break;
        case 0x6c348:
            if(clock&1){if(parked.charge==16){open_vehicle_flap(parked);vehicle_phase=0x6c386;counter=50;}}
            break;
        case 0x6c386:if(!--counter){vehicle_phase=0x6c3a6;counter=200;}break;
        case 0x6c3a6:{
            uint8_t wait=counter>>8;
            if(wait)--wait;
            else{
                wait=random.next()&15;const int slot=allocate();
                if(slot>=0){auto& a=actors[slot];a.flags=0x80000000;a.handler=0x6c4ee;a.frame=0x6fbe6;a.x=word(parked.x);a.y=word(parked.y)+32;a.vx=((random.next()&3)+1)*kOne;a.vy=-((random.next()&7)+2)*kOne;if((random.next()&7)==2){a.delay=0xff00;a.vx=9*kOne;}}
            }
            counter=(uint16_t(wait)<<8)|uint8_t(counter-1);
            if(!(counter&255)){vehicle_phase=0x6c47a;exit_vehicle(parked,p);player_phase=0x6c482;}
            break;}
        case 0x6c47a:break;
        default:break;
        }
        parked.handler=vehicle_phase;
    }
    for(auto& a:actors){
        if(a.handler!=0x6c4ee)continue;
        a.frame=a.index?0x6fcac:0x6fc96;if(a.index)--a.index;
        const int col=(uint16_t(a.x+8)>>4)-4,row=uint16_t(a.y+16)>>4;
        if(col>=0 && col<visual.w && row<visual.h && assets.collision_flags(visual.ids[row*visual.w+col])){high(a.vy,-((random.next()&7)+4));high(a.vx,word(a.vx)+1);a.index=5;}
        a.vy=word(a.vy)==4?4*kOne:add(a.vy,0x8000);
        if(a.delay&0xff00)a.frame=(clock&2)?0x6fe7a:0x6fe64;
        const int32_t x=add(static_cast<int32_t>((uint32_t(uint16_t(a.x))<<16)|a.fraction_x),a.vx),y=add(static_cast<int32_t>((uint32_t(uint16_t(a.y))<<16)|a.fraction_y),a.vy);
        a.x=word(x);a.y=word(y);a.fraction_x=uint32_t(x)&65535;a.fraction_y=uint32_t(y)&65535;
        if(!(a.flags&0x80000000))a={};
    }
    step_vehicle_flap(parked);
    ++clock;if(exit_timer && !--exit_timer)finished=true;
}
}
