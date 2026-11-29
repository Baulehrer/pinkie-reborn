#include "gate.hpp"
namespace pinkie {
GateResult step_gate(int x,int y,int target_x,int target_y,uint32_t tick,bool visible,bool down,bool fire_edge) {
    GateResult result{y,false,false};if(!visible)return result;
    result.y=static_cast<int16_t>((y&~3)|((tick&4) ? 3 : 0));
    result.nearby=static_cast<uint16_t>(target_x+8-x)<32 && static_cast<uint16_t>(target_y+56-result.y)<48;
    if(result.nearby)result.y=static_cast<int16_t>(result.y|3);
    result.enter=result.nearby && down && fire_edge;return result;
}
}
