#pragma once
#include <cstdint>
#include <istream>
#include <string>
#include <vector>
#include "player.hpp"
namespace pinkie {
// Text format: duration in PAL ticks, then held controls; # begins a comment.
class Replay {
public:
    bool load(std::istream& in, std::string& error);
    InputState at(uint64_t tick) const;
    int ticks() const { return ticks_; }
private:
    struct Segment { int end; InputState input; };
    std::vector<Segment> segments_;
    int ticks_ = 0;
};
}
