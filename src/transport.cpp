#include "transport.hpp"
namespace pinkie {
namespace {
int word(int32_t n){return static_cast<int16_t>(uint32_t(n)>>16);}
void set_word(int32_t& n,int v){n=static_cast<int32_t>((uint32_t(uint16_t(v))<<16)|(uint32_t(n)&65535));}
void frame(Transport& a){a.frame=(a.phase==1?0x703ce:a.phase==4?0x703e4:0x703b8)+(a.rightward?0x42:0);}
void view_x(Player& p,int x){p.portal_camera=true;p.portal_view_x=x;}
}
Transport spawn_transport(const ObjectRecord& r){
    auto parameter=[&](size_t i){return i<r.payload.size()?r.payload[i]:0;};
    Transport a;a.x=r.px*kOne;a.y=(r.py-32)*kOne;a.origin=r.px;
    a.rightward=parameter(0)!=0;a.left=parameter(1)*16+64;a.right=parameter(2)*16+64;
    a.destination=parameter(3)*16+64;a.launch_right=parameter(4)!=0;
    a.part.active=true;a.part.frame=0x7047e;a.part.handler=0x7a44a;return a;
}
void step_player_launch(Player& p,const Assets& assets,Level& level){
    const int old_x=word(p.x),old_y=word(p.y);
    const bool left=(uint32_t(p.vx)>>24)!=0;
    p.frame_address=left?0x6ef02:0x6ef18;
    p.y=static_cast<int32_t>(uint32_t(p.y)+uint32_t(p.vy));p.x=static_cast<int32_t>(uint32_t(p.x)+uint32_t(p.vx));
    // At 0x73ad0 the reference reads longword zero; its low word is 6 in the linked artifact.
    const int col=(uint16_t(word(p.x)+(left?8:24))>>4)-4,row=uint16_t(word(p.y)+(left?6:0))>>4;
    int kind=0,flags=0;
    if(col>=0 && col<level.w && row<level.h){const auto id=level.ids[row*level.w+col];kind=assets.tile_class(id);flags=assets.collision_flags(id);}
    if((uint32_t(p.vy)>>24) && kind==13){p.flags&=~4u;p.water_air=480;}
    if(flags==1){p.mode=PlayerMode::Normal;p.portal_camera=false;p.vx=p.vy=0;set_word(p.x,old_x);set_word(p.y,old_y);}
    p.portal_view_x=word(p.x);p.portal_view_y=word(p.y);
}
void step_transport(Transport& a,Player& p,const Assets& assets,Level& level,uint32_t tick){
    if(a.phase==0){
        const int sign=a.rightward?1:-1;a.vx=static_cast<int32_t>(uint32_t(a.vx)+uint32_t(sign*0x4000));
        int32_t speed=sign<0?static_cast<int32_t>(0u-uint32_t(a.vx)):a.vx;
        if(word(speed)==1 || word(speed)==2)speed=kOne;
        a.vx=sign<0?static_cast<int32_t>(0u-uint32_t(speed)):speed;a.x=static_cast<int32_t>(uint32_t(a.x)+uint32_t(a.vx));
        if(a.vx<0 && word(a.x)<a.left)a.rightward=true;else if(a.vx>=0 && word(a.x)>a.right)a.rightward=false;
        frame(a);
        if(p.mode==PlayerMode::Normal && uint16_t(word(p.x)+16-word(a.x))<64 && uint16_t(word(p.y)+16-word(a.y))<64){
            a.phase=1;p.mode=PlayerMode::Transported;p.sound_event=0x114;p.portal_camera=true;p.portal_view_x=word(p.x);p.portal_view_y=word(p.y);
        }
    }else if(a.phase==1){
        frame(a);
        const int target_y=(word(a.y)+10)&~3,py=word(p.y)&~3;
        if(target_y!=py)set_word(p.y,word(p.y)+(target_y>py?4:-4));
        const int target_x=(word(a.x)+(a.rightward?16:0))&~7,px=word(p.x)&~7;
        if(target_x!=px)set_word(p.x,word(p.x)+(target_x>px?4:-4));
        else{a.phase=2;set_word(p.y,word(p.y)+5000);}
    }else if(a.phase==2){
        view_x(p,word(a.x));
        const int current=word(a.x)&~3,target=a.destination&~3;
        if(target==current){a.rightward=a.launch_right;frame(a);a.phase=3;a.timer=12;}
        else{
            const int delta=target<current?-3:3;set_word(a.x,word(a.x)+delta);set_word(p.x,word(p.x)+delta);a.rightward=delta>0;frame(a);
            if(!(tick&7))p.sound_event=0x11a;
        }
    }else if(a.phase==3){
        if(!--a.timer){
            a.phase=4;a.timer=12;set_word(p.vx,a.rightward?8:-8);set_word(p.vy,-8);p.sound_event=0xe4;p.mode=PlayerMode::Launched;
            set_word(p.y,word(a.y));step_player_launch(p,assets,level);
        }
    }else if(a.phase==4){frame(a);if(!--a.timer)a.phase=5;
    }else{
        const int current=word(a.x)&~3,target=a.origin&~3;
        if(target==current)a.phase=0;
        else{const int delta=target<current?-3:3;set_word(a.x,word(a.x)+delta);a.rightward=delta>0;frame(a);}
    }
}
void step_transport_part(Transport& a){
    constexpr uint32_t left[]={0x7047e,0x70494,0x704aa,0x70494};
    constexpr uint32_t right[]={0x7043c,0x70452,0x70468,0x70452};
    a.part.frame=(a.rightward?right:left)[a.part_index/4];
    if(a.part_delay)--a.part_delay;else{a.part_delay=3;a.part_index=(a.part_index+4)%16;}
    set_word(a.part.x,word(a.x));set_word(a.part.y,word(a.y));
}
}
