#pragma once
#include <algorithm>
#include <charconv>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include "atomic_file.hpp"
#include <vector>
#include "bindings.hpp"
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif
namespace pinkie {
struct Settings {
    PadBindings pad_bindings=default_pad_bindings();
    int deadzone=16000;bool invert_y=false;
    KeyBindings bindings=default_bindings();
    bool widescreen_levels=false,collection_overview=false;
    int width=640,height=512,aspect=0,scaling=0;
    int screen_effect=0,effect_strength=50;
    std::string audio_device,controller_guid;int controller_ordinal=0;
    bool fullscreen=false;int monitor=-1;
    bool vsync=true,muted=false;
    bool alternate_music=false;
    int sound_profile=0,stereo_width=100;
    int master_volume=100,music_volume=100,effect_volume=100;
    static std::filesystem::path path(){
        if(auto root=environment_path("XDG_CONFIG_HOME");!root.empty())return root/"pinkie-port/settings.ini";
#ifdef _WIN32
        if(auto root=environment_path("APPDATA");!root.empty())return root/"pinkie-reborn/settings.ini";
#else
        if(auto root=environment_path("HOME");!root.empty())return root/".config/pinkie-port/settings.ini";
#endif
        return {};
    }
    bool save() const {
        const auto destination=path();if(destination.empty())return false;
        std::error_code ec;std::filesystem::create_directories(destination.parent_path(),ec);if(ec)return false;
        AtomicFile file;if(!file.prepare(destination))return false;
        {std::ofstream out(file.path());out<<"collection_overview="<<collection_overview<<"\n";out<<"widescreen_levels="<<widescreen_levels<<"\nversion=1\nwidth="<<width<<"\nheight="<<height<<"\naspect="<<aspect<<"\nscaling="<<scaling<<"\nvsync="<<vsync<<"\nmaster_volume="<<master_volume<<"\nmusic_volume="<<music_volume<<"\neffect_volume="<<effect_volume<<"\nmuted="<<muted<<"\nsound_profile="<<sound_profile<<"\nstereo_width="<<stereo_width<<"\n";for(size_t a=0;a<action_count;++a)for(size_t slot=0;slot<2;++slot)out<<"key_"<<a<<"_"<<slot<<"="<<bindings[a][slot]<<"\n";out<<"controller_guid="<<controller_guid<<"\ncontroller_ordinal="<<controller_ordinal<<"\n";out<<"alternate_music="<<alternate_music<<"\n";out<<"audio_device="<<audio_device<<"\n";out<<"fullscreen="<<fullscreen<<"\nmonitor="<<monitor<<"\n";out<<"screen_effect="<<screen_effect<<"\neffect_strength="<<effect_strength<<"\n";out<<"deadzone="<<deadzone<<"\ninvert_y="<<invert_y<<"\n";for(size_t a=0;a<action_count;++a)for(size_t slot=0;slot<2;++slot)out<<"pad_"<<a<<"_"<<slot<<"="<<pad_bindings[a][slot]<<"\n";out.close();if(!out)return false;}
        if(!file.commit())return false;
#ifdef __EMSCRIPTEN__
        EM_ASM({ if (Module.pinkieSave) Module.pinkieSave(); });
#endif
        return true;
    }
    void load(){
        std::ifstream in(path());std::string line;
        while(std::getline(in,line)){
            const auto at=line.find('=');if(at==std::string::npos)continue;
            const auto key=line.substr(0,at),value=line.substr(at+1);
            if(key=="controller_guid"){if(value.empty() || (value.size()==32 && value.find_first_not_of("0123456789abcdefABCDEF")==std::string::npos))controller_guid=value;continue;}
            if(key=="audio_device"){if(value.size()<=256 && value.find_first_of("\r\n")==std::string::npos)audio_device=value;continue;}
            int n=0;
            const auto r=std::from_chars(value.data(),value.data()+value.size(),n);
            if(r.ec!=std::errc{}||r.ptr!=value.data()+value.size())continue;
            if(key=="collection_overview" && (n==0 || n==1))collection_overview=n;
            else if(key=="alternate_music" && (n==0 || n==1))alternate_music=n;
            else if(key=="controller_ordinal" && n>=0 && n<64)controller_ordinal=n;
            else if(key=="fullscreen" && (n==0 || n==1))fullscreen=n;
            else if(key=="monitor" && n>=-1 && n<64)monitor=n;
            else if(key=="screen_effect" && n>=0 && n<=2)screen_effect=n;
            else if(key=="effect_strength" && n>=0 && n<=100)effect_strength=n;
            else if(key=="deadzone" && n>=1000 && n<=30000)deadzone=n;
            else if(key=="invert_y" && (n==0 || n==1))invert_y=n;
            else if(key.starts_with("pad_")){
                for(size_t a=0;a<action_count;++a)for(size_t slot=0;slot<2;++slot)
                    if(key=="pad_"+std::to_string(a)+"_"+std::to_string(slot) && n>=-1 && n<SDL_GAMEPAD_BUTTON_COUNT)pad_bindings[a][slot]=n;
            }
            else if(key.starts_with("key_")){
                for(size_t a=0;a<action_count;++a)for(size_t slot=0;slot<2;++slot)
                    if(key=="key_"+std::to_string(a)+"_"+std::to_string(slot) && n>=0 && n!=SDLK_ESCAPE && n!=SDLK_F1 && n!=SDLK_F2 && n!=SDLK_F3 && n!=SDLK_F4 && n!=SDLK_F5 && n!=SDLK_F6)bindings[a][slot]=static_cast<SDL_Keycode>(n);
            }
            else if(key=="width"&&n>=320&&n<=16384)width=n;
            else if(key=="height"&&n>=256&&n<=16384)height=n;
            else if(key=="widescreen_levels" && (n==0 || n==1))widescreen_levels=n;
            else if(key=="aspect"&&n>=0&&n<=2)aspect=n;
            else if(key=="scaling"&&n>=0&&n<=2)scaling=n;
            else if(key=="master_volume"&&n>=0&&n<=100)master_volume=n;
            else if(key=="music_volume"&&n>=0&&n<=100)music_volume=n;
            else if(key=="effect_volume"&&n>=0&&n<=100)effect_volume=n;
            else if(key=="sound_profile"&&n>=0&&n<=2)sound_profile=n;
            else if(key=="stereo_width"&&n>=0&&n<=200)stereo_width=n;
            else if(key=="muted"&&(n==0||n==1))muted=n;
            else if(key=="vsync"&&(n==0||n==1))vsync=n;
        }
    }
};
}
