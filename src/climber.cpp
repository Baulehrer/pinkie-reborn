#include "climber.hpp"
namespace pinkie {
namespace {
int word(int32_t n){return static_cast<int16_t>(uint32_t(n)>>16);}
int32_t add(int32_t a,int32_t b){return static_cast<int32_t>(uint32_t(a)+uint32_t(b));}
void set_word(int32_t& n,int v){n=static_cast<int32_t>((uint32_t(uint16_t(v))<<16)|(uint32_t(n)&65535));}
struct Cell {int index=-1,kind=0,flags=0,raw=0,row=0;};
Cell cell(const Assets& a,const Level& l,int x,int y){
    const int col=(uint16_t(x)>>4)-4,row=uint16_t(y)>>4;
    if(col<0 || col>=l.w || row>=l.h)return {-1,0,0,0,row};
    const int index=row*l.w+col;const auto id=l.ids[index];return {index,a.tile_class(id),a.collision_flags(id),id,row};
}
int marker(const Level& l,int x,int y){
    const int col=(uint16_t(x)>>4)-4,row=uint16_t(y)>>4;
    for(const auto& entry:l.lst)if(entry.first==row*120+col)return entry.second;
    return 0;
}
void vehicle_contact(ClimberNode& a,Vehicle* v){
    if(!v || uint16_t(word(a.y)+32-v->anchor_y)>=128)return;
    if(word(v->x)<word(a.x)){
        if(uint16_t(word(a.x)-word(v->x))>=32)return;
        v->vx=-3*kOne;if(v->extension){a.vx=kOne;a.flags|=1;v->vx=0;}
    }else{
        if(uint16_t(word(v->x)-word(a.x))>=32)return;
        v->vx=3*kOne;if(v->extension){a.vx=-kOne;a.flags&=~1u;v->vx=0;}
    }
}
bool touch(ClimberNode& a,bool head,bool head_active,Player& p){
    if(!(a.flags&0x80000000) || p.invulnerable || uint16_t(word(p.x)+24-word(a.x))>=40)return false;
    const auto dy=uint16_t(word(a.y)-word(p.y));if(dy>=64)return false;
    if(dy<=54)return true;
    p.sound_event=0x7e;set_word(p.vy,-10);
    if(!head && head_active){a.handler=0x79774;a.stun=375;}
    return false;
}
void save_chain(ClimberNode& a,Level& l){
    if(a.chain_cell>=0 && a.chain_cell<int(l.ids.size())){a.saved[a.saved_count]=l.ids[a.chain_cell];l.ids[a.chain_cell]=37;}
    a.chain_cell-=l.w;++a.saved_count;
}
void restore_chain(ClimberNode& a,Level& l){
    a.chain_cell+=l.w;--a.saved_count;
    if(a.chain_cell>=0 && a.chain_cell<int(l.ids.size()))l.ids[a.chain_cell]=a.saved[a.saved_count];
}
void slope(ClimberNode& a,const Assets& assets,const Level& level){
    a.flags&=~0x20000000u;if(uint32_t(a.vy)>>24)return;
    const int row=uint16_t(word(a.y)+20)>>4;
    for(int r:{row,row-1}){
        const auto* profile=assets.slope(cell(assets,level,word(a.x)+16,r*16).kind);if(!profile)continue;
        const int h=profile->height[uint16_t(word(a.x))&15];if(h==255)continue;
        const int surface=r*16+h-8;
        if(uint16_t(word(a.y)+35-surface)<18){set_word(a.y,surface-32);a.vy=kOne;a.flags|=0x60000000;}
    }
}
}
Climber spawn_climber(const ObjectRecord& r){
    auto parameter=[&](size_t i){return i<r.payload.size()?r.payload[i]:0;};
    Climber a;a.body.x=r.px*kOne;a.body.y=r.py*kOne;a.body.flags=parameter(0)?1:0;
    a.left=parameter(1)*16+64;a.right=parameter(2)*16+64;a.config=parameter(3);
    a.head={};a.head.frame=0x7060a;a.head.handler=0x6e2ea;a.head.flags=0x80000000;
    a.orb.active=false;return a;
}
ClimberResult step_climber(Climber& c,bool head,Player& p,const Assets& assets,Level& level,uint32_t tick,Vehicle* vehicle){
    auto& a=head?c.head:c.body;ClimberResult result;
    auto contact=[&](){result.damage|=touch(a,head,c.head_active,p);};
    auto wait=[&](){if(!--a.timer)a.handler=a.next;};
    auto head_y=[&](){set_word(c.head.y,word(a.y)+a.offset);};
    auto pause=[&](uint32_t next,uint16_t timer){a.handler=0x797ee;a.next=next;a.timer=timer;};
    if(a.handler==0x6e2ea)return result;
    if(a.handler==0x79774){if(a.offset!=8)++a.offset;head_y();if(!--a.stun)a.handler=0x79818;return result;}
    if(a.handler==0x797ee || a.handler==0x797ea){if(a.handler==0x797ea)vehicle_contact(a,vehicle);contact();wait();return result;}
    if(a.handler==0x799b2){vehicle_contact(a,vehicle);if(c.head.handler==0x6e2ea)a.handler=0x79818;return result;}
    if(a.handler==0x79818){
        vehicle_contact(a,vehicle);contact();
        const int sign=(a.flags&1)?1:-1;a.vx=add(a.vx,sign*0x8000);
        int32_t speed=sign<0?static_cast<int32_t>(0u-uint32_t(a.vx)):a.vx;
        if(word(speed)==2 || word(speed)==3)speed=2*kOne;
        a.vx=sign<0?static_cast<int32_t>(0u-uint32_t(speed)):speed;a.x=add(a.x,a.vx);
        if(a.vx<0 && word(a.x)<c.left)a.flags|=1;else if(a.vx>=0 && word(a.x)>c.right)a.flags&=~1u;
        slope(a,assets,level);set_word(c.head.x,word(a.x));if(a.offset)--a.offset;head_y();
        a.frame=(a.flags&1)?0x70586:0x7055a;c.head.frame=(a.flags&1)?0x70636:0x7060a;if(tick&2)a.frame+=22;
        if((a.flags&0x80000000) && !(tick&127)){
            const int count=(c.config&1?1:0)+(c.config&2?2:0);
            for(int i=0;i<count;++i){WalkerShot shot;shot.x=(word(a.x)-8+((a.flags&1)?36:0)-((a.flags&0x20000)?18:0))*kOne;shot.y=(word(a.y)-18)*kOne;
                shot.flags|=0x50000;shot.bounce=-9;shot.timer=100;shot.vx=((a.flags&1)?6:-6)*kOne;shot.vy=0;result.shots.push_back(shot);a.flags^=0x20000;}
            a.handler=0x797ea;a.next=0x79818;a.timer=40;return result;
        }
        if((word(a.x)&14)!=8)return result;
        const int mark=marker(level,word(a.x),word(a.y)-4);
        if(mark!=((a.flags&1)?53:52))return result;
        set_word(a.x,word(a.x)&~1);c.head.origin_y=word(c.head.y);c.head.handler=0x797ee;c.head.next=0x799d0;c.head.timer=25;c.head.flags=a.flags;
        const auto location=cell(assets,level,word(a.x),word(a.y)+4);c.head.chain_cell=location.index<0?-1:location.index+1-level.w;
        c.head.saved_count=0;c.head.chain_phase=1;save_chain(c.head,level);a.handler=0x799b2;return result;
    }
    contact();
    if(a.handler==0x799d0){
        set_word(a.y,word(a.y)-4);set_word(a.vy,-4);if(++a.chain_phase==4){a.chain_phase=0;save_chain(a,level);}
        const int mark=marker(level,word(a.x),word(a.y));
        if(mark==55)pause(0x79a82,25);
        else if(!a.chain_phase && mark==54 && (a.flags&0x80000000))pause(0x79b30,25);
    }else if(a.handler==0x79a82){
        if(++a.chain_phase==4){a.chain_phase=0;restore_chain(a,level);}
        set_word(a.y,word(a.y)+4);set_word(a.vy,4);
        if(!a.chain_phase && marker(level,word(a.x),word(a.y))==54 && (a.flags&0x80000000))pause(0x79b30,25);
        else if(a.origin_y==word(a.y)){a.handler=0x6e2ea;restore_chain(a,level);}
    }else if(a.handler==0x79b30){
        a.frame=(a.flags&1)?0x7064c:0x70620;c.orb={};c.orb.frame=0x705b2;c.orb.handler=0x79c0e;c.orb.flags=a.flags;
        c.orb.x=word(a.x)*kOne;c.orb.y=word(a.y)*kOne;c.orb.vx=((a.flags&1)?2:-2)*kOne;c.orb.vy=-6*kOne;
        c.orb_spawned=true;result.new_orb=true;a.handler=0x79b96;
    }else if(a.handler==0x79b96){
        if((c.orb.flags&0x10000) && (word(c.orb.x)&~15)==(word(a.x)&~15)){
            c.orb.active=false;c.orb.frame=0x6eca6;c.orb.handler=0x6e2ea;a.frame=(a.flags&1)?0x70636:0x7060a;
            pause(word(a.vy)==4?0x79a82:0x799d0,40);
        }
    }
    return result;
}
bool step_climber_orb(Climber& c,Player& p,const Assets& assets,const Level& level,uint32_t tick,uint16_t gate){
    auto& a=c.orb;if(!a.active)return false;
    a.x=add(a.x,a.vx);a.vy=word(a.vy)==6?6*kOne:add(a.vy,0x8000);a.y=add(a.y,a.vy);
    if(!(uint32_t(a.vy)>>24)){
        const auto hit=cell(assets,level,word(a.x)+16,word(a.y));
        if(hit.flags && hit.raw!=124){
            set_word(a.vy,-6);
            if(!(a.flags&0x10000)){
                const int x=(word(a.x)+16)+(a.vx<0?-48:48),y=hit.row*16;
                if(!cell(assets,level,x,y).flags){a.vx=static_cast<int32_t>(0u-uint32_t(a.vx));a.flags|=0x10000;}
            }
        }
    }
    a.frame=(uint32_t(a.vx)>>24)?0x705b2:0x705de;if(!(uint32_t(a.vy)>>24))a.frame+=22;
    return (a.flags&0x80000000) && contact(p,word(a.x),word(a.y),tick,gate);
}
}
