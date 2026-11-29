// Music playback through libopenmpt (World 1 = DF0:WORLD1.MOD, WP-11).
//
// Native original SFX scripts/samples are mixed with the tracker music.
#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include "sfx.hpp"

struct SDL_AudioStream;

namespace pinkie {

class Music {
public:
    ~Music();
    bool load(const std::string& path, std::string& error);
    bool load_effects(const std::string& path,std::string& error) {return effects_.load(path,error);}
    void effect_tick(uint16_t event=1) {effects_.tick(event);}
    void set_volumes(int master,int music,int effects,bool muted=false);
    bool set_sound_profile(int profile,int stereo_width);
    bool start(const std::string& device_name={});
    bool device_removed(uint32_t id);
    bool output_active()const{return device_!=0;}
    const std::string& output_name()const{return output_name_;}
    bool output_fallback()const{return output_fallback_;}
    void pause_output(bool paused);
    void stop();
    // Render `frames` stereo frames at 44.1 kHz into the SDL stream.
    void pump(int frames);
    const std::vector<int16_t>& render(int frames);
    bool loaded() const { return module_ != nullptr; }
    bool channel_muted(unsigned channel) const;
    double rms(int frames = 4096);   // used by the music check

private:
    int profile_=-1,stereo_width_=-1,original_interpolation_=8;
    bool original_amiga_=false;
    int master_volume_=100,music_volume_=100,effect_volume_=100;
    bool muted_=false;
    void* module_ext_ = nullptr;
    void* module_ = nullptr;         // openmpt_module*
    SDL_AudioStream* stream_ = nullptr;
    uint32_t device_ = 0,physical_device_=0;
    std::string output_name_;bool output_fallback_=false;
    SoundEffects effects_;
    std::vector<int16_t> buffer_;
};

}  // namespace pinkie
