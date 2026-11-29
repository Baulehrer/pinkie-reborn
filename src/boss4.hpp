#pragma once
#include "boss1.hpp"
namespace pinkie {
struct Boss4:Boss1 {
    uint32_t pose=0;
    uint8_t jump=0,stun=0,hits=0;
    int16_t saved_vx=0;
    void start(const Assets& assets,Player& player,bool intro,OriginalRandom seed={});
    void prepare(const Player& player,const Assets& assets);
    void step(Player& player,Level& collision,const Assets& assets);
    void phase(Player& player);
    void damage(Player& player);
    void stamp(uint32_t resource);
    int allocate_actor();
};
}
