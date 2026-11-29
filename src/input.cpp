#include "input.hpp"

#include <SDL3/SDL.h>
#include <algorithm>
#include "controller_selection.hpp"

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

bool InputMap::pressed(Action action) const {
    const auto& keys=bindings_[static_cast<size_t>(action)];
    return (keys[0] && held_.contains(keys[0])) || (keys[1] && held_.contains(keys[1])) ||
        (action==Action::Fire && keys[0]==SDLK_LCTRL && held_.contains(SDLK_RCTRL));
}
InputMap::~InputMap(){close_devices();}
void InputMap::open_device(uint32_t id){
    if(gamepads_.contains(id))return;
    if(auto* pad=SDL_OpenGamepad(id)){
        gamepads_.emplace(id,pad);
        if(controller_resolved_ && !controller_guid_.empty() && !gamepads_.contains(selected_controller_)){
            char guid[33];SDL_GUIDToString(SDL_GetGamepadGUIDForID(id),guid,sizeof(guid));
            if(controller_guid_==guid)selected_controller_=id;
        }
    }
}
void InputMap::open_devices(){
    int count=0;auto* ids=SDL_GetGamepads(&count);
    for(int i=0;i<count;++i)open_device(ids[i]);
    SDL_free(ids);
}
void InputMap::close_devices(){
    for(auto [id,pad]:gamepads_){(void)id;SDL_CloseGamepad(pad);}
    gamepads_.clear();
}
InputState InputMap::state(bool on_map) const {
    InputState in=state_;
    // Space is a keyboard action on the map, not joystick Up. Keep the
    // actual Up key and gamepad directions independent of the boarding key.
    if(on_map){
        in.jump=false;const auto& map_keys=bindings_[static_cast<size_t>(Action::Map)];
        for(auto key:bindings_[static_cast<size_t>(Action::Jump)])
            if(key && key!=map_keys[0] && key!=map_keys[1] && held_.contains(key))in.jump=true;
    }
    if(!gamepad_focus_)return in;
    const int deadzone=std::clamp(deadzone_,1000,30000);
    SDL_JoystickID selected=0;
    if(!controller_guid_.empty()){
        if(!controller_resolved_){
            for(const auto& choice:controller_choices())if(choice.guid==controller_guid_ && choice.ordinal==controller_ordinal_)selected_controller_=choice.id;
            controller_resolved_=selected_controller_!=0;
        }
        selected=selected_controller_;
        if(!selected || !gamepads_.contains(selected) || !SDL_GamepadConnected(gamepads_.at(selected)))return in;
    }
    if(suppress_gamepads_){
        bool held=false;
        for(auto [id,pad]:gamepads_){
            if(selected && selected!=id)continue;
        if(!SDL_GamepadConnected(pad))continue;
            held |= std::abs(int(SDL_GetGamepadAxis(pad,SDL_GAMEPAD_AXIS_LEFTX)))>deadzone || std::abs(int(SDL_GetGamepadAxis(pad,SDL_GAMEPAD_AXIS_LEFTY)))>deadzone;
            for(int button=0;button<SDL_GAMEPAD_BUTTON_COUNT;++button)held |= SDL_GetGamepadButton(pad,static_cast<SDL_GamepadButton>(button));
        }
        if(held)return in;
        suppress_gamepads_=false;
    }
    for(auto [id,pad]:gamepads_){
        if(selected && selected!=id)continue;
        if(!SDL_GamepadConnected(pad))continue;
        const int x=SDL_GetGamepadAxis(pad,SDL_GAMEPAD_AXIS_LEFTX);
        int y=SDL_GetGamepadAxis(pad,SDL_GAMEPAD_AXIS_LEFTY);if(invert_y_)y=-y;
        auto pressed=[&](Action action){bool result=false;for(int button:pad_bindings_[static_cast<size_t>(action)])if(button>=0 && button<SDL_GAMEPAD_BUTTON_COUNT)result|=SDL_GetGamepadButton(pad,static_cast<SDL_GamepadButton>(button));return result;};
        in.left|=x < -deadzone || pressed(Action::Left);
        in.right|=x > deadzone || pressed(Action::Right);
        in.jump|=y < -deadzone || pressed(Action::Jump);
        in.down|=y > deadzone || pressed(Action::Down);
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
    if (event.type == SDL_EVENT_QUIT) {
        quit_ = true;
        return;
    }
    if(event.type==SDL_EVENT_GAMEPAD_ADDED){open_device(event.gdevice.which);return;}
    if(event.type==SDL_EVENT_GAMEPAD_REMOVED){
        auto found=gamepads_.find(event.gdevice.which);
        if(found!=gamepads_.end()){SDL_CloseGamepad(found->second);gamepads_.erase(found);}
        return;
    }
    if(event.type==SDL_EVENT_WINDOW_FOCUS_GAINED){gamepad_focus_=true;return;}
    if (event.type == SDL_EVENT_WINDOW_FOCUS_LOST) {
        gamepad_focus_=false;held_.clear();
        state_ = {};
        return;
    }
    if (event.type != SDL_EVENT_KEY_DOWN && event.type != SDL_EVENT_KEY_UP) return;
    const bool down = event.type == SDL_EVENT_KEY_DOWN;
    if (down) held_.insert(event.key.key);
    else held_.erase(event.key.key);
    state_.left = pressed(Action::Left);
    state_.right = pressed(Action::Right);
    state_.jump = pressed(Action::Jump);
    state_.fire = pressed(Action::Fire);
    state_.confirm = pressed(Action::Confirm);
    state_.restart = pressed(Action::Restart);
    state_.give_up = pressed(Action::GiveUp);
    state_.shop = pressed(Action::Shop);
    state_.map_toggle = pressed(Action::Map);
    state_.pause = pressed(Action::Pause);
    state_.down = pressed(Action::Down);
    if (down && event.key.key == SDLK_ESCAPE) quit_ = true;
}

}  // namespace pinkie
