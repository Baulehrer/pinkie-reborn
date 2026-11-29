#pragma once
#include "player.hpp"
namespace pinkie {
// Type 5 and type 25 share the original vertical oscillator and contact caller.
struct Bouncer {
    int32_t x=0,y=0,vy=0;
    uint32_t flags=0,frame=0x702dc,handler=0x7aad6;
    int16_t top=0,bottom=0,index=0,delay=0;
};
Bouncer spawn_bouncer(const ObjectRecord& record);
// Returns a request for the shared damage mediator. Bounce changes only Vy's word.
bool step_bouncer(Bouncer& actor,Player& player);
}
