#include "bouncer.hpp"
#include <array>
namespace pinkie {
namespace {
int word(int32_t value) {return static_cast<int16_t>(static_cast<uint32_t>(value)>>16);}
int32_t add(int32_t a,int32_t b) {return static_cast<int32_t>(static_cast<uint32_t>(a)+static_cast<uint32_t>(b));}
void animate(Bouncer& a) {
    constexpr std::array<uint32_t,4> hazard={0x7029a,0x702b0,0x702c6,0x702dc};
    constexpr std::array<uint32_t,4> spring={0x70cbe,0x70cd4,0x70cea,0x70d00};
    constexpr std::array<uint32_t,4> compressed={0x70d16,0x70d2c,0x70d16,0x70d00};
    const auto& frames=a.handler==0x7aad6 ? hazard : a.handler==0x7aadc ? spring : compressed;
    a.frame=frames[static_cast<uint16_t>(a.index)/4];
    if(a.delay)a.delay=static_cast<int16_t>(a.delay-1);
    else {a.delay=a.handler==0x7aaee ? 25 : 1;a.index=static_cast<int16_t>((a.index+4)%16);}
    if(a.handler==0x7aaee && a.frame==0x70d00)a.handler=0x7aadc;
}
}
Bouncer spawn_bouncer(const ObjectRecord& record) {
    Bouncer a;a.x=record.px*kOne;a.y=record.py*kOne;
    auto byte=[&](size_t n){return n<record.payload.size() ? record.payload[n] : uint8_t{0};};
    a.flags=byte(0) ? 0x10 : 0;a.top=static_cast<int16_t>(byte(1)*16);a.bottom=static_cast<int16_t>(byte(2)*16);
    if(record.type==25){a.frame=0x70cbe;a.handler=0x7aadc;}return a;
}
bool step_bouncer(Bouncer& a,Player& p) {
    animate(a);
    bool damage=false;
    if(!p.invulnerable) {
        const uint16_t dx=static_cast<uint16_t>(word(p.x)+24-word(a.x));
        const uint16_t dy=static_cast<uint16_t>(word(p.y)+23-word(a.y));
        if(dx<48 && dy<48) {
            if(dy<12) {
                p.sound_event=0x7e;
                p.vy=static_cast<int32_t>(0xfff40000u|(static_cast<uint32_t>(p.vy)&0xffff));
                if(a.handler==0x7aadc){a.index=0;a.delay=5;a.handler=0x7aaee;a.frame=0x70d16;}
            } else if(a.handler==0x7aad6)damage=true;
        }
    }
    const int terminal=(a.flags&0x10) ? 2 : -2;
    if(word(a.vy)==terminal)a.vy=terminal*kOne;
    else a.vy=add(a.vy,(a.flags&0x10) ? 0x2000 : -0x2000);
    a.y=add(a.y,a.vy);
    if(static_cast<uint32_t>(a.vy)>>24) {if(word(a.y)<a.top)a.flags|=0x10;}
    else if(word(a.y)>a.bottom)a.flags&=~0x10u;
    return damage;
}
}
