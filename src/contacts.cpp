#include "contacts.hpp"
namespace pinkie {
namespace {
int word(int32_t v) {return static_cast<int16_t>(static_cast<uint32_t>(v)>>16);}
int32_t add(int32_t a,int32_t b) {return static_cast<int32_t>(static_cast<uint32_t>(a)+static_cast<uint32_t>(b));}
}
bool contact(const Player& p,int x,int y,uint32_t tick,uint16_t gate,ContactBox box) {
    if(!(tick&1) || gate || p.invulnerable!=0)return false;
    const unsigned size=box==ContactBox::Large48 ? 48 : 32;
    if(size==48 && p.frame_address==0x6f246)return false;
    return static_cast<uint16_t>(word(p.x)+static_cast<int>(size/2)-x)<size &&
           static_cast<uint16_t>(word(p.y)+static_cast<int>(size/2)-y)<size;
}
bool enemy_contact(const Player& p,int x,int y,uint32_t tick,bool visible,uint16_t gate,uint32_t handler) {
    if(!visible || (handler ? handler : player_handler(p.mode))==0x7a05e)return false;
    return contact(p,x,y,tick,gate);
}
bool apply_contact_damage(Player& p,OriginalRandom& random,bool force,uint16_t lock) {
    if(p.invulnerable!=0)return false;
    const unsigned choice=random.next()&3;
    p.sound_event=choice<2 ? 0x16e : (choice==2 ? 0x174 : 0x186);
    return request_player_hit(p,p.sound_event,force,lock);
}
bool idle_random_visit(OriginalRandom& random,uint32_t tick,bool suspension_active,uint16_t charge) {
    if(!(tick&2) || suspension_active || charge)return false;
    return (random.next()&31)==15;
}
bool life_contact(Player& p,int x,int y,uint32_t frame,uint32_t tick,uint16_t gate) {
    if(!contact(p,x,y,tick,gate))return false;
    if(frame==0x6efde) {p.lives=static_cast<int16_t>(p.lives+1);p.sound_event=0xf0;}
    return true;
}
PatrolEnemy spawn_patrol_enemy(int x,int y) {
    PatrolEnemy e;e.x=x*kOne;e.y=y*kOne;e.left=static_cast<int16_t>(x-24);e.right=static_cast<int16_t>(x+24);return e;
}
void step_patrol_enemy(PatrolEnemy& e,uint32_t tick) {
    e.frame=(static_cast<uint32_t>(e.vx)>>24) ? 0x701ea : 0x70242;
    if(tick&2)e.frame+=22;
    const int direction=(e.flags&1) ? 1 : -1;
    e.vx=add(e.vx,direction*0x8000);
    int32_t v=direction<0 ? static_cast<int32_t>(0u-static_cast<uint32_t>(e.vx)) : e.vx;
    if(word(v)==1 || word(v)==2)v=kOne;
    e.vx=direction<0 ? static_cast<int32_t>(0u-static_cast<uint32_t>(v)) : v;
    e.x=add(e.x,e.vx);
    if(static_cast<uint32_t>(e.vx)>>24) {
        if(word(e.x)<e.left)e.flags|=1;
    } else if(word(e.x)>e.right)e.flags&=~1u;
}
bool step_tail_enemy(PatrolEnemy& e,uint32_t tick,uint8_t type,bool visible) {
    if(type==29 || type==30){
        e.frame=e.vx<0?0x706e6:0x706fc;
        bool fire=false,advance=true;
        if(type==29 && visible){
            ++e.attack;
            if(e.attack>75){
                e.frame+=44;
                if(e.attack==100){e.attack=0;fire=true;}
                else advance=false;
            }
        }
        if(advance && !(tick&8)){
            const auto pose=e.frame;
            const int direction=(e.flags&1)?1:-1;
            e.vx=add(e.vx,direction*0x8000);
            int32_t speed=direction<0?static_cast<int32_t>(0u-uint32_t(e.vx)):e.vx;
            if(word(speed)==2 || word(speed)==3)speed=2*kOne;
            e.vx=direction<0?static_cast<int32_t>(0u-uint32_t(speed)):speed;
            e.x=add(e.x,e.vx);
            if(e.vx<0 && word(e.x)<e.left)e.flags|=1;
            else if(e.vx>=0 && word(e.x)>e.right)e.flags&=~1u;
            e.frame=pose;
        }
        return fire;
    }
    uint32_t frame=0x6ee68;
    if(type==31 || type==32){
        constexpr uint32_t sequence[]={0x70a2a,0x70a40,0x70a2a,0x70a56};
        frame=sequence[e.animation_index];
        if(e.animation_delay)--e.animation_delay;
        else{e.animation_delay=2;e.animation_index=(e.animation_index+1)%4;}
    }
    if(type<=34)step_patrol_enemy(e,tick);
    else{
        const int direction=(e.flags&16)?1:-1;
        const int terminal=direction*2;
        e.vy=word(e.vy)==terminal?terminal*kOne:add(e.vy,direction*0x2000);
        e.y=add(e.y,e.vy);
        if(e.vy<0 && word(e.y)<e.left)e.flags|=16;
        else if(e.vy>=0 && word(e.y)>e.right)e.flags&=~16u;
    }
    e.frame=frame;
    return false;
}

}
