#pragma once
#include <array>
#include "vehicle.hpp"
#include "checkpoint.hpp"
namespace pinkie {
// Fixed actor group 0x71470; independent of the 35 generic actor slots.
struct PortalSequence:FixedParts {
    int16_t mode=0,height=0,center_x=0,center_y=0;
    int16_t frame_shift=0;
    bool on_foot_entry=false;
    void begin_entry(const ObjectRecord& marker,Player& player,Vehicle& vehicle,const Checkpoint* checkpoint=nullptr,int16_t level=0);
    void begin_exit(int gate_y,Player& player,Vehicle& vehicle);
    void step(Player& player,Vehicle& vehicle,uint32_t tick,Checkpoint* checkpoint=nullptr);
private:
    void rays(uint32_t tick);
    void release(Player& player,Vehicle& vehicle,Checkpoint* checkpoint);
};
}
