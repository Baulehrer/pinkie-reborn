#pragma once
#include "platform_paths.hpp"
#include "audio.hpp"
#include "settings.hpp"
#include <filesystem>
#include <memory>
namespace pinkie {
class SoundPreview {
public:
    bool active()const{return bool(music_);}
    void stop(){music_.reset();ticks_=0;}
    bool start(const std::filesystem::path& assets,const Settings& settings,std::string& error){
        stop();auto next=std::make_unique<Music>();
        auto module=assets/"music"/(settings.alternate_music?"level-1-0.MOD":"level-0-0.MOD");
        std::error_code inspect_error;if(!std::filesystem::is_regular_file(module,inspect_error))module=assets/"WORLD1.MOD";
        if(!next->load(path_utf8(module),error)||!next->load_effects(path_utf8(assets/"sfx.bin"),error))return false;
        if(!next->start(settings.audio_device)){error="Audioausgabe nicht verfuegbar";return false;}
        music_=std::move(next);device_=settings.audio_device;return true;
    }
    void tick(const Settings& settings){
        if(!music_)return;
        if(device_!=settings.audio_device){music_->start(settings.audio_device);device_=settings.audio_device;}
        music_->set_sound_profile(settings.sound_profile,settings.stereo_width);
        int envelope=std::min({100,(ticks_+1)*20,(50-ticks_)*20});
        music_->set_volumes(settings.master_volume*envelope/100,settings.music_volume,settings.effect_volume,settings.muted);
        music_->effect_tick(ticks_==25?0x17a:1);music_->pump(882);
        if(++ticks_>=50)stop();
    }
private:
    std::unique_ptr<Music> music_;int ticks_=0;std::string device_;
};
}
