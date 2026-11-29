#pragma once
#include <array>
#include <cstdint>
namespace pinkie {
struct ShopActor {
    uint32_t frame=0x6eca6,handler=0x6e2ea;
    int32_t x=0,y=0;
    uint32_t flags=0;
};
// Original 35-slot generic pool: 11 descending pipe allocations, ascending coins.
struct ShopActors {
    std::array<ShopActor,35> slots{};
    uint16_t count=0,low_word=0;
    uint32_t animation_tick=0;
    void reset();
    bool purchase(int column,int row);
    void step(bool animate=true);
    uint8_t graphic(uint8_t tile) const;
};
}
