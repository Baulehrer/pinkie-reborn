#pragma once
#include <SDL3/SDL.h>
namespace pinkie {
// Regaining focus never resumes gameplay without an explicit user action.
class FocusPause {
public:
    bool active=false,focused=true;
    bool handle(const SDL_Event& event,bool allow_pause=true){
        if(event.type==SDL_EVENT_WINDOW_FOCUS_LOST || event.type==SDL_EVENT_WINDOW_MINIMIZED){focused=false;if(allow_pause)active=true;return allow_pause;}
        if(event.type==SDL_EVENT_WINDOW_FOCUS_GAINED)focused=true;
        return false;
    }
    void resume(bool menu_closed){if(focused && menu_closed)active=false;}
};
}
