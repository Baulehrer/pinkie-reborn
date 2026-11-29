#include "replay.hpp"
#include <algorithm>
#include <charconv>
#include <limits>
#include <sstream>
namespace pinkie {
bool Replay::load(std::istream& in, std::string& error) {
    Replay parsed;
    std::string line;
    int number = 0;
    auto fail = [&](const std::string& message) {
        error = "replay line " + std::to_string(number) + ": " + message;
        return false;
    };
    while (std::getline(in, line)) {
        ++number;
        line = line.substr(0, line.find('#'));
        std::istringstream row(line);
        std::string word;
        if (!(row >> word)) continue;
        int duration = 0;
        const auto result = std::from_chars(word.data(), word.data() + word.size(), duration);
        if (result.ec != std::errc{} || result.ptr != word.data() + word.size() || duration <= 0 ||
            duration > std::numeric_limits<int>::max() - parsed.ticks_) return fail("invalid duration");
        InputState input;
        bool any = false, none = false;
        while (row >> word) {
            if (word == "none") none = true;
            else if (word == "left") input.left = true;
            else if (word == "down") input.down = true;
            else if (word == "right") input.right = true;
            else if (word == "jump") input.jump = true;
            else if (word == "fire") input.fire = true;
            else if (word == "confirm") input.confirm = true;
            else if (word == "restart") input.restart = true;
            else if (word == "give_up") input.give_up = true;
            else if (word == "shop") input.shop = true;
            else if (word == "map_toggle") input.map_toggle = true;
            else if (word == "pause") input.pause = true;
            else return fail("unknown control " + word);
            if (word != "none") any = true;
        }
        if ((!any && !none) || (any && none)) return fail("use controls or none");
        parsed.ticks_ += duration;
        parsed.segments_.push_back({parsed.ticks_, input});
    }
    if (in.bad()) return fail("read failure");
    if (parsed.ticks_ == 0) return fail("empty replay");
    *this = std::move(parsed);
    error.clear();
    return true;
}
InputState Replay::at(uint64_t tick) const {
    const auto it = std::upper_bound(segments_.begin(), segments_.end(), tick,
        [](uint64_t value, const Segment& segment) { return value < static_cast<uint64_t>(segment.end); });
    return it == segments_.end() ? InputState{} : it->input;
}
}
