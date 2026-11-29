#pragma once
#include <SDL3/SDL_keycode.h>
#include <SDL3/SDL_gamepad.h>
#include <array>
namespace pinkie {
enum class Action {Left,Right,Jump,Fire,Confirm,Restart,GiveUp,Shop,Map,Pause,Down,Count};
constexpr size_t action_count=static_cast<size_t>(Action::Count);
using PadBindings=std::array<std::array<int,2>,action_count>;
inline PadBindings default_pad_bindings(){return {{{SDL_GAMEPAD_BUTTON_DPAD_LEFT,-1},{SDL_GAMEPAD_BUTTON_DPAD_RIGHT,-1},{SDL_GAMEPAD_BUTTON_EAST,SDL_GAMEPAD_BUTTON_DPAD_UP},{SDL_GAMEPAD_BUTTON_SOUTH,-1},{SDL_GAMEPAD_BUTTON_WEST,-1},{SDL_GAMEPAD_BUTTON_NORTH,-1},{-1,-1},{-1,-1},{SDL_GAMEPAD_BUTTON_BACK,-1},{SDL_GAMEPAD_BUTTON_START,-1},{SDL_GAMEPAD_BUTTON_DPAD_DOWN,-1}}};}
using KeyBindings=std::array<std::array<SDL_Keycode,2>,action_count>;
inline KeyBindings default_bindings(){return {{{SDLK_LEFT,0},{SDLK_RIGHT,0},{SDLK_UP,SDLK_SPACE},{SDLK_LCTRL,SDLK_LALT},{SDLK_RETURN,0},{SDLK_R,0},{SDLK_Q,0},{SDLK_S,0},{SDLK_SPACE,SDLK_TAB},{SDLK_P,0},{SDLK_DOWN,0}}};}
inline constexpr std::array<const char*,action_count> action_names={"Links","Rechts","Springen / Hoch","Feuer","Bestaetigen","Neustart","Versuch aufgeben","Shop","Kartenaktion","Pause","Runter"};
}

namespace pinkie {
// Swap complete binding groups: shared defaults such as Space retain their
// relationship. Replacing clears the candidate from all previous slots.
template<class Bindings,class Value>
bool resolve_binding(Bindings& bindings,size_t action,size_t slot,Value candidate,bool swap,Value empty){
    if(action>=bindings.size() || slot>=bindings[action].size() || candidate==empty)return false;
    const Value old=bindings[action][slot];
    for(auto& pair:bindings)for(auto& value:pair){
        if(value==candidate)value=swap?old:empty;
        else if(swap && old!=empty && value==old)value=candidate;
    }
    bindings[action][slot]=candidate;return true;
}
}
