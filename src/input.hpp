// Host keyboard/gamepad mapping; original electrical joystick decode is reconstructed.
// Arrows -> directions, Up/Space -> up/jump, Ctrl/Alt -> active-low fire.
// Space also activates original map boarding; Tab is an alternative.
// Enter/R/P are session controls of the port.
// Q requests the original 50-tick give-up transition (raw Amiga key 0x10).
#pragma once

#include <set>
#include <vector>
#include "bindings.hpp"
#include "player.hpp"

union SDL_Event;
struct SDL_Gamepad;

namespace pinkie {

// Raw electrical joystick decode at 0x6d2d8..0x6d348 (fire is active low).
uint16_t decode_joystick(uint16_t joy1dat, bool fire_line_high);
uint16_t original_input_word(const InputState& input);

class InputMap {
public:
    void set_bindings(const KeyBindings& keys,const PadBindings& pads){keys_=keys;pads_=pads;}
    void handle(const SDL_Event& event);
    // After a menu: nothing is held, and buttons count only after they have been released once.
    void release_all(){held_.clear();wait_for_release_=true;}
    InputState state(const std::vector<SDL_Gamepad*>& gamepads,bool on_map=false);

private:
    bool held(Action action) const;
    KeyBindings keys_=default_bindings();
    PadBindings pads_=default_pad_bindings();
    std::set<uint32_t> held_;
    bool wait_for_release_=false;
};

}  // namespace pinkie
