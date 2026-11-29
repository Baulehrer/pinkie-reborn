#pragma once
#include "boss1.hpp"
namespace pinkie {
struct Boss3Shot {int16_t cell=0;uint16_t timer=0;int32_t vx=0,vy=0;};
struct Boss3:Boss1 {
    uint32_t move_cursor=0,move_start=0,shot_cursor=0,shot_start=0;
    uint16_t move_wait=0,shot_wait=0;
    int16_t target_y=0;
    uint8_t stage=0,hit_lock=0;
    std::array<uint8_t,3> hits{},animation{};
    std::array<Boss3Shot,10> shots{};
    void start(const Assets& assets,Player& player,bool intro,OriginalRandom seed={});
    void prepare(const Player& player,const Assets& assets);
    void step(Player& player,Level& collision,const Assets& assets);
    void phase(Player& player);
    void configure();
    void movement();
    void shooting(Player& player);
    void hit_test(Player& player);
    void animate_heads();
    void write(int address,uint8_t value);
    void stamp(uint32_t resource,int destination);
    void register_hit(int index,Player& player);
    int allocate_actor();
};
}
