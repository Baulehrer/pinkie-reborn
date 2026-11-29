#pragma once
#include <SDL3/SDL.h>
#include <algorithm>
#include <map>
#include <string>
#include <vector>
namespace pinkie {
struct ControllerChoice {SDL_JoystickID id;std::string guid,name;int ordinal;};
inline std::vector<ControllerChoice> controller_choices(){
    int count=0;auto* ids=SDL_GetGamepads(&count);std::vector<SDL_JoystickID> sorted;
    if(ids){sorted.assign(ids,ids+count);}
    SDL_free(ids);std::sort(sorted.begin(),sorted.end());
    std::map<std::string,int> ordinals;std::vector<ControllerChoice> result;
    for(auto id:sorted){char guid[33];SDL_GUIDToString(SDL_GetGamepadGUIDForID(id),guid,sizeof(guid));const char* name=SDL_GetGamepadNameForID(id);int ordinal=ordinals[guid]++;result.push_back({id,guid,name?name:"Gamepad",ordinal});}
    return result;
}
inline std::string controller_button_name(SDL_GamepadType type,SDL_GamepadButton button){
    const bool ps=type==SDL_GAMEPAD_TYPE_PS3 || type==SDL_GAMEPAD_TYPE_PS4 || type==SDL_GAMEPAD_TYPE_PS5;
    const bool nintendo=type==SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_PRO || type==SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_PAIR || type==SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_LEFT || type==SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_RIGHT;
    if(button==SDL_GAMEPAD_BUTTON_LEFT_SHOULDER)return ps?"L1":nintendo?"L":"LB";
    if(button==SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER)return ps?"R1":nintendo?"R":"RB";
    switch(SDL_GetGamepadButtonLabelForType(type,button)){
        case SDL_GAMEPAD_BUTTON_LABEL_A:return "A";case SDL_GAMEPAD_BUTTON_LABEL_B:return "B";
        case SDL_GAMEPAD_BUTTON_LABEL_X:return "X";case SDL_GAMEPAD_BUTTON_LABEL_Y:return "Y";
        case SDL_GAMEPAD_BUTTON_LABEL_CROSS:return "Kreuz";case SDL_GAMEPAD_BUTTON_LABEL_CIRCLE:return "Kreis";
        case SDL_GAMEPAD_BUTTON_LABEL_SQUARE:return "Quadrat";case SDL_GAMEPAD_BUTTON_LABEL_TRIANGLE:return "Dreieck";
        default:break;
    }
    const char* name=SDL_GetGamepadStringForButton(button);return name?name:"Nicht belegt";
}

}
