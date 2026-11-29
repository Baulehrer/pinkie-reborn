#pragma once
#include <cstdint>
namespace pinkie {
// 0x77bde: camera target (Pinkie on foot), not the generic object contact box.
struct GateResult { int y=0; bool nearby=false, enter=false; };
GateResult step_gate(int x,int y,int target_x,int target_y,uint32_t tick,bool visible,bool down,bool fire_edge);
}
