#pragma once
#include <array>
#include <cstdint>
namespace pinkie {
struct FixedActor {
    uint32_t frame=0x6eca6,handler=0x6e2ea;
    int32_t x=0,y=0;
    int16_t timer=0;
};
// Original fixed group 0x71470, shared by portal rays and vehicle bridge.
struct FixedParts {std::array<FixedActor,14> actors{};};
using PortalActor=FixedActor;
}
