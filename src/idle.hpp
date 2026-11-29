#pragma once
#include "contacts.hpp"
#include "vehicle.hpp"
namespace pinkie {
// Dedicated fixed actor at 0x70dc0; independent of the 35 generic slots.
struct IdleOverlay {
    uint32_t frame=0xffffffff,target_frame=0;
    int32_t x=0,y=0;
    int16_t dx=0,dy=0,timer=0;
    bool vehicle=false;
    void visit(const Player& player,const Vehicle& car,OriginalRandom& random,uint32_t tick,uint16_t charge=0,int suspension=-1,uint32_t player_frame=0,uint32_t body_frame=0);
    void update(const Player& player,const Vehicle& car);
    bool active() const {return frame!=0xffffffff;}
};
void step_idle_pose(Player& player,uint32_t tick);
}
