#pragma once
#include "boss1.hpp"
namespace pinkie {
struct Boss2:Boss1 {
    uint32_t pose=0x91f60,resume_phase=0x6e2ea;
    int anchor=50*120+34;
    int16_t target_y=0,direction=0,travel=0,extension=0,spread=0,head_y=0,contact_y=0,contact_x=0;
    uint8_t mouth=8,animation=0,health=3;
    void start(const Assets& assets,Player& player,bool intro,OriginalRandom seed={});
    void prepare(const Player& player,const Assets& assets);
    void step(Player& player,Level& collision,const Assets& assets);
    void phase(Player& player);
    void head(Player& player);
    void stamp(uint32_t resource,int destination);
    void write(int address,uint8_t value);
    void stamp_pose();
    void horizontal_limit();
    void wait(uint32_t next,uint16_t delay);
    void stretch_pause();
    void arms(bool retract);
    int allocate_actor();
};
}
