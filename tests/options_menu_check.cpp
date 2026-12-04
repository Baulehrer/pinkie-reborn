#define PINKIE_DEFAULT_RESOURCES ""
#define PINKIE_RELATIVE_RESOURCES "../share/pinkie"
#define PINKIE_INSTALLED_RESOURCES "/usr/share/pinkie"
#include "options_menu.hpp"
#include <cstdio>
int main(){
    pinkie::Settings s;pinkie::OptionsMenu menu;
    auto key=[&](SDL_Keycode code){SDL_Event event{};event.type=SDL_EVENT_KEY_DOWN;event.key.key=code;menu.handle(event,s,nullptr,nullptr);};
    auto pad=[&](SDL_GamepadButton code){SDL_Event event{};event.type=SDL_EVENT_GAMEPAD_BUTTON_DOWN;event.gbutton.button=code;menu.handle(event,s,nullptr,nullptr);};
    menu.open_root(true);key(SDLK_F1);key(SDLK_DOWN);key(SDLK_DOWN);key(SDLK_DOWN);key(SDLK_RETURN);bool ok=s.scaling==1&&menu.active&&!menu.quit;
    key(SDLK_UP);key(SDLK_UP);key(SDLK_UP);key(SDLK_UP);key(SDLK_RETURN);ok &= s.widescreen_levels;
    menu.open_root(true);key(SDLK_RETURN);ok &=!menu.active&&menu.request==pinkie::OptionsMenu::Request::NewGame;
    key(SDLK_F4);key(SDLK_F2);key(SDLK_DOWN);key(SDLK_DOWN);key(SDLK_RETURN);key(SDLK_RIGHT);key(SDLK_TAB);
    ok &= s.bindings[0][0]==SDLK_RIGHT&&s.bindings[1][0]==SDLK_LEFT;
    key(SDLK_F3);key(SDLK_DOWN);key(SDLK_DOWN);key(SDLK_RETURN);pad(SDL_GAMEPAD_BUTTON_SOUTH);pad(SDL_GAMEPAD_BUTTON_WEST);
    ok &= s.pad_bindings[0][0]==SDL_GAMEPAD_BUTTON_SOUTH&&s.pad_bindings[size_t(pinkie::Action::Fire)][0]==SDL_GAMEPAD_BUTTON_DPAD_LEFT;
    for(auto type:{SDL_EVENT_GAMEPAD_ADDED,SDL_EVENT_GAMEPAD_REMOVED,SDL_EVENT_WINDOW_FOCUS_LOST,SDL_EVENT_WINDOW_FOCUS_GAINED}){SDL_Event event{};event.type=type;ok &= !menu.handle(event,s,nullptr,nullptr);}
    key(SDLK_TAB);key(SDLK_UP);key(SDLK_RETURN);key(SDLK_UP);key(SDLK_RETURN);ok &= menu.request_sound_test;
    s.sound_profile=2;s.stereo_width=20;s.alternate_music=true;key(SDLK_UP);key(SDLK_UP);key(SDLK_UP);key(SDLK_RETURN);ok &= s.sound_profile==0&&s.stereo_width==100&&!s.alternate_music;
    menu.open_root(false);menu.can_give_up=false;menu.request=pinkie::OptionsMenu::Request::None;key(SDLK_DOWN);key(SDLK_DOWN);key(SDLK_RETURN);key(SDLK_RETURN);ok &= menu.active&&menu.request==pinkie::OptionsMenu::Request::None;
    menu.open_root(false);key(SDLK_DOWN);key(SDLK_DOWN);key(SDLK_DOWN);key(SDLK_DOWN);key(SDLK_RETURN);ok &= !menu.quit;key(SDLK_RETURN);ok &= menu.quit;
    menu.quit=false;menu.can_continue=true;menu.request=pinkie::OptionsMenu::Request::None;
    menu.open_root(true);key(SDLK_RETURN);ok &= menu.request==pinkie::OptionsMenu::Request::ContinueSave&&!menu.active;
    menu.request=pinkie::OptionsMenu::Request::None;menu.open_root(true);key(SDLK_DOWN);key(SDLK_RETURN);
    ok &= menu.active&&menu.request==pinkie::OptionsMenu::Request::None;key(SDLK_RETURN);
    ok &= menu.request==pinkie::OptionsMenu::Request::NewGame&&!menu.active;
    menu.request=pinkie::OptionsMenu::Request::None;menu.open_root(true);
    for(int i=0;i<5;++i){key(SDLK_DOWN);}key(SDLK_RETURN);key(SDLK_DOWN);key(SDLK_RETURN);
    ok &= menu.save_slot==1 && menu.request==pinkie::OptionsMenu::Request::SelectSlot;
    menu.request=pinkie::OptionsMenu::Request::None;menu.can_restore_backup=true;
    key(SDLK_DOWN);key(SDLK_DOWN);key(SDLK_RETURN);ok &= menu.request==pinkie::OptionsMenu::Request::None;
    key(SDLK_RETURN);ok &= menu.request==pinkie::OptionsMenu::Request::RestoreBackup;
    menu.open_root(false);for(int i=0;i<6;++i)key(SDLK_DOWN);key(SDLK_RETURN);
    ok &= menu.active;key(SDLK_RETURN);ok &= menu.active;
    std::puts(ok?"Root actions, keyboard/pad conflict swap, hotplug passthrough and quit confirmation passed":"Options menu failed");return ok?0:1;
}
