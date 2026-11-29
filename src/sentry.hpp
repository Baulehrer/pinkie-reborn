#pragma once
#include "walker.hpp"
namespace pinkie {
struct Sentry {
    int32_t x=0,y=0,vx=-kOne,vy=0;
    uint32_t frame=0x70aae;
    uint16_t index=0,delay=0,fall_ticks=0,backoff=0;
    bool attacking=false;
};
inline Sentry spawn_sentry(const ObjectRecord& r){Sentry a;a.x=r.px*kOne;a.y=r.py*kOne;if(!r.payload.empty() && r.payload[0])a.vx=kOne;return a;}
struct SentryResult {bool damage=false;std::optional<WalkerShot> shot;};
SentryResult step_sentry(Sentry& actor,Player& player,const Assets& assets,const Level& level,uint32_t tick,bool visible,int section,uint16_t gate);
}
