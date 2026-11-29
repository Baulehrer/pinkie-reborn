#include "drop.hpp"
namespace pinkie {
namespace {
int word(int32_t n){return static_cast<int16_t>(uint32_t(n)>>16);}
void set_word(int32_t& n,int v){n=static_cast<int32_t>((uint32_t(uint16_t(v))<<16)|(uint32_t(n)&65535));}
bool solid(const Assets& a,const Level& l,int x,int y){
    const int col=(uint16_t(x)>>4)-4,row=uint16_t(y)>>4;
    return col>=0 && col<l.w && row<l.h && a.collision_flags(l.ids[row*l.w+col]);
}
void free(WalkerShot& a){a={};a.active=false;a.frame=0x6eca6;a.handler=0x6e2ea;a.flags=0;a.timer=0;a.bounce=0;}
}
DropZone spawn_drop_zone(const ObjectRecord& r){
    auto parameter=[&](size_t i){return i<r.payload.size()?r.payload[i]:0;};
    DropZone a;a.left=r.px;a.top=r.py;a.right=parameter(0)*16+64;a.bottom=parameter(1)*16+64;
    a.countdown=a.period=parameter(2);a.splitting=r.type==16;return a;
}
std::optional<WalkerShot> step_drop_zone(DropZone& a,Player& p,OriginalRandom& random,int camera_x,int camera_y){
    if(word(p.x)<=a.left || word(p.x)>=a.right || word(p.y)<=a.top || word(p.y)>=a.bottom)return {};
    if(--a.countdown)return {};
    a.countdown=a.period;WalkerShot child;
    child.frame=a.splitting?0x7085c:0x706e6;child.handler=a.splitting?0x792e8:0x7911e;
    child.x=(camera_x+80+random.next())*kOne;child.y=(camera_y-32)*kOne;child.vx=child.vy=0;
    if(a.splitting){p.sound_event=0x108;child.y+=(64+(random.next()&127))*kOne;}
    return child;
}
bool step_drop_child(WalkerShot& a,Player& p,const Assets& assets,const Level& level,ShotResult& result){
    if(a.handler==0x7911e){
        a.frame=0x706e6;set_word(a.vx,-5);
        if(word(a.x)<word(p.x)){a.frame=0x706fc;set_word(a.vx,5);}
        set_word(a.y,word(a.y)+8);
        if(solid(assets,level,word(a.x)+16,word(a.y)+40)){a.handler=0x7914c;set_word(a.y,word(a.y)&~15);a.index=25;}
    }else if(a.handler==0x7914c){
        if(solid(assets,level,word(a.x)+16,word(a.y)+50))a.x=static_cast<int32_t>(uint32_t(a.x)+uint32_t(a.vx));
        if(!--a.index){a.handler=0x79180;a.frame+=44;a.index=12;}
    }else if(a.handler==0x79180){
        if(!--a.index){
            p.sound_event=0xae;
            constexpr int velocity[4][2]={{-5,-1},{-3,-4},{5,-1},{3,-4}};
            for(const auto& v:velocity){WalkerShot child;child.handler=0x79254;child.x=(word(a.x)-4)*kOne;child.y=(word(a.y)+20)*kOne;
                child.vx=v[0]*kOne;child.vy=(word(a.y)+16<word(p.y)?-v[1]:v[1])*kOne;result.spawned.push_back(child);}
            free(a);
        }
    }else if(a.handler==0x792e8){
        constexpr uint32_t frames[]={0x7085c,0x70872,0x7085c,0x70872,0x7085c,0x70872,0x7085c,0x70872,0x7085c,0x70872,0x7085c,0x70872,0x7085c,0x70872,0x70888,0x7089e,0x708b4,0x6eca6};
        a.frame=frames[uint16_t(a.index)/4];
        if(a.delay)--a.delay;else{a.delay=1;a.index=static_cast<int16_t>((a.index+4)%72);}
        if(a.frame==0x6eca6){
            p.sound_event=0x10e;a.frame=0x708ca;a.handler=0x79208;a.vx=-4*kOne;a.vy=-4*kOne;a.index=a.delay=0;
            set_word(a.x,word(a.x)-4);
            for(int n=0;n<2;++n){WalkerShot child;child.frame=0x708ca;child.handler=0x79208;
                child.x=(word(a.x)+(n==0?8:-4))*kOne;child.y=(word(a.y)+(n==0?-6:12))*kOne;
                child.vx=n==0?4*kOne:-kOne/2;child.vy=n==0?-2*kOne:4*kOne;result.spawned.push_back(child);}
            set_word(a.x,word(a.x)-12);set_word(a.y,word(a.y)-12);
        }
    }else return false;
    return true;
}
}
