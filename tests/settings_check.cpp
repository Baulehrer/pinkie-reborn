#include "settings.hpp"
#include <cstdio>
#include <chrono>
#ifdef _WIN32
#include <windows.h>
#endif
int main(){
    const auto directory=std::filesystem::temp_directory_path()/("pinkie-settings-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    if(!std::filesystem::create_directory(directory))return 1;
    auto config=[](const std::filesystem::path& path) {
#ifdef _WIN32
        return SetEnvironmentVariableW(L"XDG_CONFIG_HOME",path.c_str())!=0;
#else
        return setenv("XDG_CONFIG_HOME",path.c_str(),1)==0;
#endif
    };
    if(!config(directory))return 1;
    pinkie::Settings settings;settings.width=1920;settings.height=1080;settings.fullscreen=true;settings.monitor=1;
    settings.alternate_music=true;settings.sound_profile=2;settings.stereo_width=50;settings.master_volume=35;settings.music_volume=60;settings.effect_volume=20;settings.muted=true;
    settings.controller_guid="0123456789abcdef0123456789abcdef";settings.controller_ordinal=1;settings.audio_device="Test output = Headphones";settings.deadzone=8000;settings.invert_y=true;settings.screen_effect=2;settings.effect_strength=75;settings.aspect=2;settings.scaling=2;settings.vsync=false;
    settings.bindings[0]={SDLK_A,SDLK_D};settings.pad_bindings[0]={SDL_GAMEPAD_BUTTON_NORTH,-1};
    bool ok=settings.save();pinkie::Settings loaded;loaded.load();
    ok &= loaded.width==1920&&loaded.height==1080&&loaded.fullscreen&&loaded.monitor==1&&loaded.alternate_music&&loaded.sound_profile==2&&loaded.stereo_width==50&&loaded.master_volume==35&&loaded.music_volume==60&&loaded.effect_volume==20&&loaded.muted;
    ok &= loaded.controller_guid==settings.controller_guid&&loaded.controller_ordinal==1;
    ok &= loaded.audio_device==settings.audio_device&&loaded.deadzone==8000&&loaded.invert_y&&loaded.screen_effect==2&&loaded.effect_strength==75&&loaded.aspect==2&&loaded.scaling==2&&!loaded.vsync&&loaded.bindings==settings.bindings&&loaded.pad_bindings==settings.pad_bindings;
    settings.collection_overview=true;settings.widescreen_levels=true;settings.width=1280;ok &= settings.save();pinkie::Settings updated;updated.load();ok &= updated.width==1280&&updated.widescreen_levels&&updated.collection_overview;
    const auto unicode=directory/std::filesystem::path(u8"Grüße");ok &= config(unicode);ok &= settings.save();
    pinkie::Settings international;international.load();ok &= international.width==1280&&pinkie::Settings::path().parent_path().parent_path()==unicode;
    ok &= config(directory);
    auto keys=pinkie::default_bindings();const size_t jump=size_t(pinkie::Action::Jump),map=size_t(pinkie::Action::Map);
    ok &= pinkie::resolve_binding(keys,0,0,SDL_Keycode(SDLK_SPACE),true,SDL_Keycode(0));
    ok &= keys[0][0]==SDLK_SPACE&&keys[jump][1]==SDLK_LEFT&&keys[map][0]==SDLK_LEFT;
    ok &= pinkie::resolve_binding(keys,1,0,SDL_Keycode(SDLK_LEFT),false,SDL_Keycode(0));
    ok &= keys[1][0]==SDLK_LEFT&&keys[jump][1]==0&&keys[map][0]==0;
    auto pads=pinkie::default_pad_bindings();ok &= pinkie::resolve_binding(pads,0,0,int(SDL_GAMEPAD_BUTTON_SOUTH),true,-1);
    ok &= pads[0][0]==SDL_GAMEPAD_BUTTON_SOUTH&&pads[size_t(pinkie::Action::Fire)][0]==SDL_GAMEPAD_BUTTON_DPAD_LEFT;
    {std::ofstream out(pinkie::Settings::path());out<<"width=-1\nmaster_volume=200\ndeadzone=0\nwidescreen_levels=7\nunknown=7\nkey_0_0="<<SDLK_ESCAPE<<"\npad_0_0=999\n";}
    pinkie::Settings invalid;invalid.load();ok &= !invalid.widescreen_levels&&invalid.width==640&&invalid.master_volume==100&&invalid.deadzone==16000&&invalid.bindings==pinkie::default_bindings()&&invalid.pad_bindings==pinkie::default_pad_bindings();
    auto blocked=std::filesystem::path(directory)/"blocked";{std::ofstream out(blocked);out<<"keep";}ok &= config(blocked);ok &= !settings.save();
    std::filesystem::remove_all(directory);std::puts(ok?"Settings roundtrip, invalid values, failed save and binding group swap/replace passed":"Settings failed");return ok?0:2;
}
