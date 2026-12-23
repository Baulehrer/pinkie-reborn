// The game in its window: start menu, playing, saving.
#pragma once

#include "launch.hpp"

#include <filesystem>
#include <optional>
#include <vector>

namespace pinkie {

struct WindowOptions {
    std::filesystem::path data;                   // first pack; empty: the newest import
    std::vector<std::filesystem::path> others;    // further packs
    std::vector<std::filesystem::path> disks;     // to be imported before the start menu opens
    std::optional<Launch> direct;                 // without the start menu at first
    bool wide=false;
    bool silent=false;
};

// Returns the exit code. Throws std::runtime_error if there is no window.
int run_window(const WindowOptions& options);

}  // namespace pinkie
