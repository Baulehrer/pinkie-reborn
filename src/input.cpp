#include "input.hpp"

#include <SDL3/SDL.h>
#include <algorithm>
#include <cstdlib>

namespace pinkie {

uint16_t decode_joystick(uint16_t joy, bool fire_line_high) {
    const uint16_t mixed = joy ^ (joy >> 1);
    return (fire_line_high ? 0x80 : 0) | ((joy & 2) ? 8 : 0) |
           ((joy & 0x200) ? 4 : 0) | ((mixed & 1) ? 2 : 0) | ((mixed & 0x100) ? 1 : 0);
}
uint16_t original_input_word(const InputState& in) {
    return (in.fire ? 0 : 0x80) | (in.right ? 8 : 0) | (in.left ? 4 : 0) |
           (in.down ? 2 : 0) | (in.jump ? 1 : 0);
}

bool InputMap::held(Action action) const {
    const auto& keys=keys_[static_cast<size_t>(action)];
    return (keys[0] && held_.contains(keys[0])) || (keys[1] && held_.contains(keys[1])) ||
        (action==Action::Fire && keys[0]==SDLK_LCTRL && held_.contains(SDLK_RCTRL));
}

InputState InputMap::state(const std::vector<SDL_Gamepad*>& gamepads,bool on_map) {
    constexpr int kPushed=16000;
    InputState in;
    in.left=held(Action::Left);in.right=held(Action::Right);in.jump=held(Action::Jump);in.down=held(Action::Down);
    in.fire=held(Action::Fire);in.confirm=held(Action::Confirm);in.restart=held(Action::Restart);
    in.pause=held(Action::Pause);in.map_toggle=held(Action::Map);in.give_up=held(Action::GiveUp);in.shop=held(Action::Shop);
    // Space is a keyboard action on the map, not joystick Up. Keep the
    // actual Up key and gamepad directions independent of the boarding key.
    if(on_map) {
        in.jump=false;const auto& map_keys=keys_[static_cast<size_t>(Action::Map)];
        for(auto key:keys_[static_cast<size_t>(Action::Jump)])
            if(key && key!=map_keys[0] && key!=map_keys[1] && held_.contains(key))in.jump=true;
    }
    if(wait_for_release_) {
        for(auto* pad:gamepads) {
            for(const auto axis:{SDL_GAMEPAD_AXIS_LEFTX,SDL_GAMEPAD_AXIS_LEFTY})if(std::abs(int(SDL_GetGamepadAxis(pad,axis)))>kPushed)return in;
            for(int button=0;button<SDL_GAMEPAD_BUTTON_COUNT;++button)if(SDL_GetGamepadButton(pad,static_cast<SDL_GamepadButton>(button)))return in;
        }
        wait_for_release_=false;
    }
    for(auto* pad:gamepads) {
        const int x=SDL_GetGamepadAxis(pad,SDL_GAMEPAD_AXIS_LEFTX),y=SDL_GetGamepadAxis(pad,SDL_GAMEPAD_AXIS_LEFTY);
        const auto pressed=[&](Action action) {
            const auto& buttons=pads_[static_cast<size_t>(action)];
            return std::any_of(buttons.begin(),buttons.end(),[&](int button) {
                return button>=0 && button<SDL_GAMEPAD_BUTTON_COUNT && SDL_GetGamepadButton(pad,static_cast<SDL_GamepadButton>(button));
            });
        };
        in.left|=x < -kPushed || pressed(Action::Left);
        in.right|=x > kPushed || pressed(Action::Right);
        in.jump|=y < -kPushed || pressed(Action::Jump);
        in.down|=y > kPushed || pressed(Action::Down);
        in.fire|=pressed(Action::Fire);
        in.confirm|=pressed(Action::Confirm);
        in.restart|=pressed(Action::Restart);
        in.pause|=pressed(Action::Pause);
        in.map_toggle|=pressed(Action::Map);
        in.give_up|=pressed(Action::GiveUp);
        in.shop|=pressed(Action::Shop);
    }
    return in;
}

void InputMap::handle(const SDL_Event& event) {
    if(event.type==SDL_EVENT_KEY_DOWN)held_.insert(event.key.key);
    else if(event.type==SDL_EVENT_KEY_UP)held_.erase(event.key.key);
    else if(event.type==SDL_EVENT_WINDOW_FOCUS_LOST)release_all();
}

}  // namespace pinkie
