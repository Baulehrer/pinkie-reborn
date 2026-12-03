#include "focus_pause.hpp"
#include <stdexcept>
int main(){
    auto check=[](bool ok){if(!ok)throw std::runtime_error("focus pause regression");};
    pinkie::FocusPause startup;SDL_Event lost{};lost.type=SDL_EVENT_WINDOW_FOCUS_LOST;
    check(!startup.handle(lost,false) && !startup.active && !startup.focused);
    lost.type=SDL_EVENT_WINDOW_FOCUS_GAINED;startup.handle(lost);check(!startup.active && startup.focused);
    pinkie::FocusPause pause;SDL_Event event{};
    event.type=SDL_EVENT_WINDOW_FOCUS_LOST;check(pause.handle(event)&&pause.active&&!pause.focused);
    pause.resume(true);check(pause.active);
    event.type=SDL_EVENT_WINDOW_FOCUS_GAINED;pause.handle(event);check(pause.active&&pause.focused);
    pause.resume(false);check(pause.active);pause.resume(true);check(!pause.active);
    event.type=SDL_EVENT_WINDOW_MINIMIZED;check(pause.handle(event)&&pause.active);
    event.type=SDL_EVENT_WINDOW_RESTORED;pause.handle(event);check(pause.active&&!pause.focused);pause.resume(true);check(pause.active);
}
