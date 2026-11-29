#pragma once
#include <array>
#include <vector>
#include "assets.hpp"
namespace pinkie {
struct TailEntry {
    uint32_t frame=0,handler=0;
    int16_t x=0,y=0;
    int object=-1;
    uint16_t timer=0;
};
enum class TailAction { Spawn, Release, Consume };
struct TailEvent {TailAction action;size_t descriptor;int object;};
class TailStream {
public:
    int16_t caller_d1() const {return caller_d1_;}
    void reset(const Level& level);
    std::vector<TailEvent> visit(uint32_t tick,int hs,int vs,const std::vector<bool>& tombstones,size_t free_slots);
    const std::array<TailEntry,64>& entries() const {return entries_;}
    void bind(size_t descriptor,int object){entries_[descriptor].object=object;}
private:
    int16_t caller_d1_=0;
    std::array<TailEntry,64> entries_{};
};
}
