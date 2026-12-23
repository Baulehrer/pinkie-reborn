// Runs the game without a window: for screenshots, recorded inputs and traces of the simulation.
#pragma once

#include "flow.hpp"
#include "replay.hpp"

#include <string>

namespace pinkie {

struct HeadlessRun {
    int frames=1;
    bool wide=false;
    std::string screenshot,trace;  // files; empty: none
};

// Returns the exit code of the program.
int run_headless(Game& game,const Replay& replay,const HeadlessRun& run);

}  // namespace pinkie
