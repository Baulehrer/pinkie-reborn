#include "original_data.hpp"
#include "walker.hpp"
#include "drop.hpp"
namespace pinkie {
namespace {
#include "hatch_tables.inc"
constexpr uint32_t Ground=0x40000000,Slope=0x20000000;
int word(int32_t v){return static_cast<int16_t>(static_cast<uint32_t>(v)>>16);}
int32_t add(int32_t a,int32_t b){return static_cast<int32_t>(static_cast<uint32_t>(a)+static_cast<uint32_t>(b));}
void set_word(int32_t& a,int v){a=static_cast<int32_t>((static_cast<uint32_t>(static_cast<uint16_t>(v))<<16)|(static_cast<uint32_t>(a)&65535));}
bool within(int n,unsigned size){return static_cast<uint16_t>(n)<size;}
bool high(int32_t v){return static_cast<uint32_t>(v)>>24;}
struct Cell {int kind=0,flags=0,index=-1,row=0;};
Cell cell(const Assets& a,const Level& l,int x,int y){
    const int col=(static_cast<uint16_t>(x)>>4)-4,row=static_cast<uint16_t>(y)>>4;
    if(col<0 || col>=l.w || row>=l.h)return {0,0,-1,row};
    const int i=row*l.w+col;const auto id=l.ids[i];return {a.tile_class(id),a.collision_flags(id),i,row};
}
uint8_t marker(const Walker& a,const Level& l){
    const int col=(static_cast<uint16_t>(word(a.x)+16)>>4)-4,row=static_cast<uint16_t>(word(a.y)+24)>>4;
    for(const auto& item:l.lst)if(item.first==row*120+col)return item.second;
    return 0;
}
template<class A>void slope(A& a,const Assets& assets,const Level& level,int foot=34,int adjust=0){
    a.slope_vx=a.slope_vy=0;a.flags&=~Slope;if(high(a.vy))return;
    const int x=word(a.x),row=static_cast<uint16_t>(word(a.y)+foot)>>4;
    for(int r:{row,row-1}){
        const auto* profile=assets.slope(cell(assets,level,x+16,r*16).kind);if(!profile)continue;
        const int h=profile->height[static_cast<uint16_t>(x)&15];if(h==255)continue;
        a.slope_vx=profile->vx;a.slope_vy=profile->vy;const int surface=r*16+h-adjust;
        if(within(word(a.y)+35-surface,18)){set_word(a.y,surface-32);a.vy=kOne;a.flags|=Ground|Slope;}
    }
}
void effect(WalkerShot& a){a.frame=0x700f8;a.handler=0x76d62;a.index=a.delay=0;}
void release(WalkerShot& a){a={};a.active=false;a.frame=0x6eca6;a.handler=0x6e2ea;a.flags=0;a.timer=0;a.bounce=0;}
void vertical(Walker& a,const Assets& assets,const Level& level){
    a.flags&=~(Ground|Slope);a.vy=word(a.vy)==8 ? 8*kOne : add(a.vy,kOne);a.y=add(a.y,a.vy);slope(a,assets,level);
    if(!(a.flags&Slope) && (cell(assets,level,word(a.x)+8,word(a.y)+32).flags || cell(assets,level,word(a.x)+23,word(a.y)+32).flags)){
        set_word(a.y,word(a.y)&~15);a.vy=0;a.flags|=Ground;
    }
}
void accelerate(Walker& a,int terminal,int increment){
    const bool right=a.flags&1;a.vx=add(a.vx,right ? increment : -increment);
    int32_t v=right ? a.vx : static_cast<int32_t>(0u-static_cast<uint32_t>(a.vx));
    if(word(v)==terminal || word(v)==terminal+1)v=terminal*kOne;
    a.vx=right ? v : static_cast<int32_t>(0u-static_cast<uint32_t>(v));a.x=add(a.x,a.vx);
}
void frame(Walker& a){
    if(a.handler==0x767ac){a.frame=(a.flags&1) ? 0x7008a : 0x70074;return;}
    if(a.handler==0x7669e){a.frame=static_cast<int8_t>(a.attack>>8)<15 ? 0x70048 : 0x7001c;if(a.flags&1)a.frame+=22;return;}
    a.frame=((a.flags&1) ? 0x6ffc4 : 0x6ff6c)+static_cast<uint16_t>(a.index)/4*22;
    if(a.delay)--a.delay;else {a.delay=3;a.index=static_cast<int16_t>((a.index+4)%16);}
}
bool contact_walker(Walker& a,Player& p,OriginalRandom& random,Vehicle* v){
    // Original 0x768bc: contact with the vehicle's wheel anchor and body X.
    if(v && within(word(a.y)+32-v->anchor_y,48) && within(word(v->x)-word(a.x),32)){
        v->vx=2*kOne;if(v->extension){a.vx=-kOne;a.flags&=~1u;v->vx=0;}
    } else if(v && within(word(a.y)+32-v->anchor_y,48) && within(word(a.x)-word(v->x),32)){
        v->vx=-2*kOne;if(v->extension){a.vx=kOne;a.flags|=1;v->vx=0;}
    }
    if((a.flags&0xc0000000)!=0xc0000000 || p.invulnerable || !within(word(p.x)+24-word(a.x),48) || !within(word(p.y)+40-word(a.y),48))return false;
    if(within(word(p.y)+40-word(a.y),12)){
        if(high(p.vy))return false;
        if(a.attachment&1){
            if(a.handler!=0x7669e && !a.part.timer){a.part.timer=125;a.handler=0x7669e;a.attack=0x0f01;}
        } else if((a.attachment&2) && (a.part.timer&255))return apply_contact_damage(p,random);
        else {a.handler=0x767ac;a.stun=375;}
        set_word(p.vy,-10);p.sound_event=0x7e;return false;
    }
    return apply_contact_damage(p,random);
}
void marker_action(Walker& a,uint8_t m,OriginalRandom& random){
    if(!m){a.flags&=~0x10000000u;return;}
    if(m>12 || (a.flags&0x10000000))return;
    a.flags|=0x10000000;const int action=marker_actions[(m-1)*8+((a.flags&1) ? 4 : 0)+(random.next()&3)];
    if(action==254)a.flags&=~1u;else if(action==255)a.flags|=1;
    else if(action){a.handler=0x77082;a.jump_script=0x771b8+(action-1)*8;a.flags&=~0x10000000u;}
}
void jump(Walker& a,Player& p,const Assets& assets,const Level& level){
    const auto& script=jump_scripts[a.jump_script==0x771c0 ? 1 : 0];
    if(a.handler==0x77082){
        if(a.vx<0){a.vx=add(a.vx,0x8000);if(a.vx>0)a.vx=0;}else if(a.vx>0){a.vx=add(a.vx,-0x8000);if(a.vx<0)a.vx=0;}
        a.x=add(a.x,a.vx);
        if(!a.vx){a.handler=0x770be;a.jump_phase=script.duration;if(a.flags&0x80000000)p.sound_event=0xd2;}
    } else if(a.handler==0x770be){
        set_word(a.y,word(a.y)-script.lift);set_word(a.x,word(a.x)+script.rise_dx);
        if(--a.jump_phase==0){a.handler=0x770f8;set_word(a.vy,-script.lift);}
    } else {set_word(a.x,word(a.x)+script.fall_dx);vertical(a,assets,level);if(a.flags&Ground)a.handler=0x765b8;}
}
void shot_frame(WalkerShot& a){
    constexpr uint32_t frames[]={0x700e2,0x700cc,0x700b6,0x700a0};a.frame=frames[static_cast<uint16_t>(a.index)/4];
    if(a.delay)--a.delay;else {a.delay=1;a.index=static_cast<int16_t>((a.index+4)%16);}
}
}
Walker spawn_walker(const ObjectRecord& r){
    Walker a;a.x=r.px*kOne;a.y=(r.py-16)*kOne;
    auto byte=[&](size_t i){return i<r.payload.size() ? r.payload[i] : uint8_t{0};};
    a.flags=byte(0) ? 1 : 0;a.left=byte(1)*16+64;a.right=byte(2)*16+64;a.config=byte(3);a.shot_flags=byte(4);a.attachment=byte(5);
    if(a.attachment&3){a.part.active=true;a.part.x=a.x;a.part.y=a.y;
        if(a.attachment&1){a.part.frame=0x70150;a.part.handler=0x767c8;}else {a.part.frame=0x7017c;a.part.handler=0x767f4;a.part.timer=255;}}
    return a;
}
WalkerResult step_walker(Walker& a,Player& p,const Assets& assets,const Level& level,OriginalRandom& random,uint32_t tick,Vehicle* vehicle){
    WalkerResult result;
    if(a.handler==0x77082 || a.handler==0x770be || a.handler==0x770f8){jump(a,p,assets,level);return result;}
    if(a.handler==0x767ac){frame(a);if(--a.stun==0){a.handler=0x765b8;a.attack=0;}return result;}
    if(a.handler==0x7669e){
        const int threshold=(a.shot_flags&16) ? 75 : (a.shot_flags&32) ? 125 : 25;
        int counter=a.attack>>8,shots=a.attack&255;
        if(counter==threshold){
            if(!shots){a.attack=0;a.handler=0x765b8;}
            else {
                if(a.flags&0x80000000)p.sound_event=0xcc;
                WalkerShot shot;shot.x=static_cast<int16_t>(word(a.x)+((a.flags&1) ? 16 : -16))*kOne;shot.y=static_cast<int16_t>(word(a.y)+13)*kOne;
                shot.vx=((a.flags&1) ? 2 : -2)*kOne;shot.vy=-4*kOne;
                if(a.config&32){shot.handler=0x76c82;shot.vx*=2;shot.vy=0;}
                shot.bounce=(a.shot_flags&64) ? -8 : -4;result.shot=shot;a.attack=static_cast<uint16_t>(shots-1);
            }
        } else a.attack=static_cast<uint16_t>(((counter+1)&255)*256+shots);
        frame(a);result.damaged=contact_walker(a,p,random,vehicle);return result;
    }
    result.damaged=contact_walker(a,p,random,vehicle);
    if((a.flags&0xc0000000)==0xc0000000 && (a.config&8)){
        ++a.attack;const int period=(a.shot_flags&1) ? 250 : (a.shot_flags&2) ? 500 : 125;
        if(a.attack==period){a.handler=0x7669e;a.attack=0x1400|((a.shot_flags&8) ? 5 : (a.shot_flags&4) ? 3 : 1);}
    }
    accelerate(a,1,0x8000);vertical(a,assets,level);
    if(a.config&1){if(high(a.vx)){if(word(a.x)<a.left)a.flags|=1;}else if(word(a.x)>a.right)a.flags&=~1u;}
    if(a.config&2){const auto m=marker(a,level);if(m<14)marker_action(a,m,random);}
    if((a.config&4) && !(tick&15) && within(word(a.y)+32-word(p.y),64)){
        if(within(word(a.x)-word(p.x),96))a.flags&=~1u;else if(within(word(p.x)-word(a.x),96))a.flags|=1;
    }
    frame(a);return result;
}
void step_walker_attachment(Walker& a,Player& p,const Assets& assets){
    if(!a.part.active)return;
    auto& part=a.part;
    set_word(part.x,word(a.x)-((a.flags&1) ? 2 : 0));const auto* f=assets.frame_at(a.frame);set_word(part.y,word(a.y)+(f ? f->y_offset : 0));
    if(part.handler==0x767c8){if(part.timer){part.frame=0x70166;if(--part.timer==0){part.frame=0x70150;p.sound_event=0x6c;}}return;}
    if(!(a.attachment&12))return;
    int timer=part.timer>>8,state=part.timer&255;
    if(!state){if(part.frame!=0x701be)part.frame+=22;}
    else if(part.frame!=0x7017c){part.frame-=22;if(part.frame==0x70192 && (part.flags&0x80000000))p.sound_event=0xb4;}
    if(timer==((a.attachment&16) ? 125 : 250)){timer=0;state^=255;}
    part.timer=static_cast<uint16_t>((((timer+1)&255)<<8)|state);
}
ShotResult step_walker_shot(WalkerShot& a,Player& p,const Assets& assets,const Level& level,OriginalRandom& random,uint32_t tick,uint16_t gate){
    ShotResult result;if(!a.active)return result;
    if(a.handler==0x771f8){
        constexpr uint32_t frames[]={0x6ed08,0x6ed1e,0x6ed34};
        constexpr int velocities[]={-1,1,-2,2,-3,3,-4,4,-5,5,-4,4,-3,3,-2,2};
        a.frame=frames[static_cast<uint16_t>(a.index)/4];
        if(a.delay)--a.delay;else{a.delay=1;a.index=static_cast<int16_t>((a.index+4)%12);}
        if(!(tick&15)){
            p.sound_event=0xe4;WalkerShot bonus;bonus.frame=0x6eda2;bonus.handler=0x772f8;bonus.timer=0;
            bonus.x=(word(a.x)-5)*kOne;bonus.y=(word(a.y)-24)*kOne;
            bonus.vx=velocities[(tick>>4)&15]*kOne;bonus.vy=-6*kOne;result.spawned.push_back(bonus);
            if(!--a.timer){effect(a);set_word(a.x,word(a.x)-12);}
        }
        return result;
    }
    if(a.handler==0x772f8){
        if(a.vx<0){a.vx=add(a.vx,0x3000);if(a.vx>0)a.vx=0;}else if(a.vx>0)a.vx=a.vx<0x3000?0:a.vx-0x3000;
        a.flags&=~(Ground|Slope);a.vy=word(a.vy)==8?8*kOne:add(a.vy,kOne);a.y=add(a.y,a.vy);slope(a,assets,level);
        if(!(a.flags&Slope) && (cell(assets,level,word(a.x)+8,word(a.y)+32).flags || cell(assets,level,word(a.x)+23,word(a.y)+32).flags)){
            set_word(a.y,word(a.y)&~15);a.vy=0;a.flags|=Ground;
        }
        a.x=add(a.x,a.vx);
        if(a.flags&Ground){a.handler=0x77324;a.delay=word(a.y);}
        return result;
    }
    if(a.handler==0x77324){
        constexpr uint32_t frames[]={0x6eda2,0x6eda2,0x6eda2,0x6eda2,0x6eda2,0x6eda2,0x6edb8,0x6edce,0x6ede4,0x6edfa,0x6ee10,0x6ee26,0x6ee3c,0x6ee52,0x6ee52,0x6ee52,0x6ee52,0x6ee52};
        constexpr int offsets[]={0,0,0,0,0,0,-2,-4,-7,-14,-26,0,0,-3,0,-1,0,0};
        a.frame=frames[static_cast<uint16_t>(a.index)];set_word(a.y,a.delay+offsets[static_cast<uint16_t>(a.index)]);
        if(++a.index==18){a.handler=0x7736a;a.index=50;}
        return result;
    }
    if(a.handler==0x7736a){
        if(!--a.index){effect(a);set_word(a.y,word(a.y)+10);return result;}
        if(a.index<=10)set_word(a.x,word(a.x)^1);
        if(within(word(p.x)+16-word(a.x),32) && within(word(p.y)+8-word(a.y),32)){
            p.sound_event=0;p.score+=30;p.money+=30;set_word(a.vy,-12);a.handler=0x75574;
        }
        return result;
    }
    if(a.handler==0x75574){a.x=add(a.x,a.vx);a.y=add(a.y,a.vy);if(!(a.flags&0x80000000))release(a);return result;}
    if(a.handler==0x773e2){
        a.frame=(tick&2)?0x70a82:0x70a6c;
        if(a.timer>25){a.vy=word(a.vy)==8?8*kOne:add(a.vy,0x4000);a.x=add(a.x,a.vx);a.y=add(a.y,a.vy);}
        ++a.timer;if(a.timer>50 && !(a.flags&0x80000000))release(a);
        return result;
    }
    if(step_drop_child(a,p,assets,level,result))return result;
    if(a.handler==0x76d62){if(!(tick&1)){a.frame+=22;if(a.frame==0x70150)release(a);}return result;}
    if(a.handler==0x7921c || a.handler==0x79208){
        const auto c=cell(assets,level,word(a.x)+6,word(a.y)+6);
        if(a.handler==0x7921c && c.flags){result.blast_cell=c.index;effect(a);return result;}
        constexpr uint32_t frames[]={0x708ca,0x708e0,0x708f6,0x7090c,0x70922,0x7090c,0x708f6,0x708e0};
        a.frame=frames[static_cast<uint16_t>(a.index)/4];
        if(a.delay)--a.delay;else{a.delay=1;a.index=static_cast<int16_t>((a.index+4)%32);}
    }
    if(a.handler==0x79254 || a.handler==0x7923c || a.handler==0x7921c || a.handler==0x79208){
        if(a.handler==0x7923c && cell(assets,level,word(a.x)+6,word(a.y)+6).flags){release(a);return result;}
        a.x=add(a.x,a.vx);a.y=add(a.y,a.vy);
        if((a.flags&0x80000000) || a.handler==0x7921c){
            if(!contact(p,word(a.x),word(a.y),tick,gate))return result;
            if(p.flags&4){if(a.flags&0x80000000){request_player_crush(p);result.damaged=true;}}
            else result.damaged=apply_contact_damage(p,random);
        }
        release(a);return result;
    }
    const bool straight=a.handler==0x76c82;
    if(straight || !(a.flags&0x10000)){
        shot_frame(a);if(!(tick&3)){WalkerShot trail;trail.timer=0;trail.bounce=0;trail.x=word(a.x)*kOne;trail.y=word(a.y)*kOne;effect(trail);result.trail=trail;}
    }
    auto hit=[&](){if(contact(p,word(a.x),word(a.y),tick,gate,ContactBox::Small32)){result.damaged=apply_contact_damage(p,random);effect(a);return true;}return false;};
    if(straight){
        const auto c=cell(assets,level,word(a.x)+16,word(a.y)+8);
        if(c.flags){if(c.kind==81)result.blast_cell=c.index;effect(a);return result;}
        slope(a,assets,level,20,-16);if(a.flags&Slope){a.vy=0;set_word(a.y,word(a.y)-4);}
        if(hit())return result;
        a.x=add(a.x,a.vx);a.y=add(a.y,a.vy);if(!(a.flags&0x80000000))release(a);return result;
    }
    if(!a.timer){effect(a);return result;}--a.timer;a.x=add(a.x,a.vx);
    if(cell(assets,level,word(a.x)+16,word(a.y)+8).flags==1){a.vx=static_cast<int32_t>(0u-static_cast<uint32_t>(a.vx));p.sound_event=0xc6;a.x=add(a.x,a.vx);return result;}
    a.vy=word(a.vy)==6 ? 6*kOne : add(a.vy,0x8000);a.y=add(a.y,a.vy);
    bool bounce=false;
    if(high(a.vy)){if(cell(assets,level,word(a.x)+16,word(a.y)).flags==1){a.vy=static_cast<int32_t>(0u-static_cast<uint32_t>(a.vy));p.sound_event=0xc6;}}
    else {
        const auto c=cell(assets,level,word(a.x)+16,word(a.y)+12);
        if(c.kind==13){effect(a);return result;}
        if(c.flags){set_word(a.y,word(a.y)&~15);bounce=true;}
        else {slope(a,assets,level,20,-16);bounce=a.flags&Slope;}
    }
    if(bounce){p.sound_event=0xc6;a.vy=a.bounce*kOne;
        if(a.flags&0x20000){if(!high(a.vx))a.vx=static_cast<int32_t>(0u-static_cast<uint32_t>(a.vx));if(word(a.x)<word(p.x))a.vx=static_cast<int32_t>(0u-static_cast<uint32_t>(a.vx));}
        else if(a.flags&0x40000){int v=random.next()&7;if(v==7)v=6;set_word(a.vx,v-3);}
        a.y=add(a.y,a.vy);
    }
    hit();return result;
}
void start_block_explosion(Level& level,Player& player,int index){
    player.sound_event=0x54;if(index<0 || static_cast<size_t>(index)>=level.ids.size())return;
    for(auto& slot:level.blast_cells)if(!slot){slot=index+1;++level.ids[index];return;}
}
void step_block_explosions(Level& level,Player& player,const Assets& assets){
    for(auto& slot:level.blast_cells){
        if(!slot)continue;
        const int index=slot-1;
        if(assets.tile_class(level.ids[index])!=82){
            for(int delta:{-level.w,level.w,-1,1}){
                if((delta==-1 && index%level.w==0) || (delta==1 && index%level.w==level.w-1))continue;
                const int next=index+delta;if(next>=0 && static_cast<size_t>(next)<level.ids.size() && assets.tile_class(level.ids[next])==81)start_block_explosion(level,player,next);
            }
            slot=0;
        } else {++level.ids[index];if(assets.tile_class(level.ids[index])!=82)level.ids[index]=0;}
    }
}
}
