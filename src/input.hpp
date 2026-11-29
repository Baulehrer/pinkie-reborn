// Host keyboard/gamepad mapping; original electrical joystick decode is reconstructed.
// Arrows -> directions, Up/Space -> up/jump, Ctrl/Alt -> active-low fire.
// Space also activates original map boarding; Tab is an alternative.
// Enter/R/P are host session controls.
// Q requests the original 50-tick give-up transition (raw Amiga key 0x10).
#pragma once

#include <set>
#include <map>
#include <string>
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
    InputMap()=default;
    ~InputMap();
    InputMap(const InputMap&)=delete;
    InputMap& operator=(const InputMap&)=delete;
    void set_bindings(const KeyBindings& bindings){bindings_=bindings;}
    void set_gamepad_bindings(const PadBindings& b,int deadzone,bool invert){pad_bindings_=b;deadzone_=deadzone;invert_y_=invert;}
    void suppress_gamepads_until_release(){suppress_gamepads_=true;}
    void select_controller(const std::string& guid,int ordinal){if(guid!=controller_guid_ || ordinal!=controller_ordinal_){controller_guid_=guid;controller_ordinal_=ordinal;selected_controller_=0;controller_resolved_=false;}}
    SDL_JoystickID selected_controller_id()const{return controller_resolved_ && gamepads_.contains(selected_controller_)?selected_controller_:0;}
    void open_devices();
    void close_devices();
    void handle(const SDL_Event& event);
    InputState state(bool on_map=false) const;
    bool quit_requested() const { return quit_; }

private:
    PadBindings pad_bindings_=default_pad_bindings();int deadzone_=16000;bool invert_y_=false;
    KeyBindings bindings_=default_bindings();
    bool pressed(Action action) const;
    std::set<uint32_t> held_;
    InputState state_;
    bool quit_ = false;
    bool gamepad_focus_=true;
    mutable bool suppress_gamepads_=false;
    mutable SDL_JoystickID selected_controller_=0;mutable bool controller_resolved_=false;
    std::string controller_guid_;int controller_ordinal_=0;
    std::map<uint32_t,SDL_Gamepad*> gamepads_;
    void open_device(uint32_t id);
};

}  // namespace pinkie
