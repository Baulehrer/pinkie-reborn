#pragma once
#include "boss4.hpp"
namespace pinkie {
struct Boss5Shot {int16_t cell=0;uint16_t state=0;int32_t vx=0,vy=0;};
struct Boss5:Boss4 {
    uint32_t animation_cursor=0x6beaa;
    uint16_t animation_cell=0x1627,bounce_timer=0,shot_index=0,shot_wait=0;
    uint8_t animation_wait=0,animation_period=3,pause=0,bob_index=0,spin_wait=0;
    std::array<Boss5Shot,10> shots{};
    void start(const Assets& assets,Player& player,bool intro,OriginalRandom seed={});
    void step(Player& player,Level& collision,const Assets& assets);
    void phase(Player& player);
    bool animate(Player& player);
    void float_motion();
    void shoot(Player& player);
    void write(int address,uint8_t value);
    uint8_t read(int address) const;
    void stamp(uint32_t resource,int destination);
    void flash();
    void spin_damage(Player& player);
};
}
