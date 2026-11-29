#include "audio.hpp"
#include "platform_paths.hpp"

#include <cmath>
#include <algorithm>
#include <cstdio>
#include <fstream>
#include <iterator>

#include <SDL3/SDL.h>
#include <libopenmpt/libopenmpt.h>
#include <libopenmpt/libopenmpt_ext.h>

namespace pinkie {

Music::~Music() {
    stop();
    if (module_ext_ != nullptr)openmpt_module_ext_destroy(static_cast<openmpt_module_ext*>(module_ext_));
    module_ext_=module_=nullptr;
}

bool Music::load(const std::string& path, std::string& error) {
    std::ifstream in(utf8_path(path), std::ios::binary);
    if (!in) {
        error = "cannot open " + path;
        return false;
    }
    std::vector<char> data((std::istreambuf_iterator<char>(in)),
                           std::istreambuf_iterator<char>());
    openmpt_module_ext* mod = openmpt_module_ext_create_from_memory(
        data.data(), data.size(), nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,
        nullptr);
    if (mod == nullptr) {
        error = "libopenmpt rejected " + path;
        return false;
    }
    // Deterministic 16-bit output across stage reloads (libopenmpt ctl "dither").
    if(!openmpt_module_ctl_set_integer(openmpt_module_ext_get_module(mod),"dither",0)){
        openmpt_module_ext_destroy(mod);error="cannot configure deterministic audio";return false;
    }
    // Original tracker 0x90c4e..0x90c6a wraps the order position to zero.
    // libopenmpt's default play-once mode fades out at that boundary.
    if(!openmpt_module_set_repeat_count(openmpt_module_ext_get_module(mod),-1)){
        openmpt_module_ext_destroy(mod);error="cannot configure continuous music";return false;
    }
    if(module_ext_ != nullptr)openmpt_module_ext_destroy(static_cast<openmpt_module_ext*>(module_ext_));
    module_ext_=mod;module_=openmpt_module_ext_get_module(mod);
    auto* loaded=static_cast<openmpt_module*>(module_);
    openmpt_module_get_render_param(loaded,OPENMPT_MODULE_RENDER_INTERPOLATIONFILTER_LENGTH,&original_interpolation_);
    original_amiga_=openmpt_module_ctl_get_boolean(loaded,"render.resampler.emulate_amiga")>0;
    profile_=stereo_width_=-1;
    return true;
}

void Music::set_volumes(int master,int music,int effects,bool muted){
    master_volume_=std::clamp(master,0,100);music_volume_=std::clamp(music,0,100);effect_volume_=std::clamp(effects,0,100);muted_=muted;
}

bool Music::set_sound_profile(int profile,int stereo_width){
    if(!module_)return false;
    profile=std::clamp(profile,0,2);stereo_width=std::clamp(stereo_width,0,200);
    if(profile==profile_ && stereo_width==stereo_width_)return true;
    auto* mod=static_cast<openmpt_module*>(module_);
    const bool amiga=profile==2 || (profile==0 && original_amiga_);
    if(!openmpt_module_set_render_param(mod,OPENMPT_MODULE_RENDER_STEREOSEPARATION_PERCENT,stereo_width) ||
       !openmpt_module_ctl_set_boolean(mod,"render.resampler.emulate_amiga",amiga) ||
       !openmpt_module_ctl_set_text(mod,"render.resampler.emulate_amiga_type",profile==2?"a500":"auto") ||
       !openmpt_module_set_render_param(mod,OPENMPT_MODULE_RENDER_INTERPOLATIONFILTER_LENGTH,profile==0?original_interpolation_:8))return false;
    profile_=profile;stereo_width_=stereo_width;return true;
}

bool Music::start(const std::string& requested) {
    if (module_ == nullptr && !effects_.loaded()) return false;
    SDL_AudioSpec spec{};
    spec.format = SDL_AUDIO_S16;
    spec.channels = 2;
    spec.freq = 44100;
    SDL_AudioDeviceID selected=SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK;
    int count=0;auto* devices=SDL_GetAudioPlaybackDevices(&count);
    for(int i=0;i<count;++i){const char* name=SDL_GetAudioDeviceName(devices[i]);if(name && !requested.empty() && requested==name){selected=devices[i];break;}}
    SDL_free(devices);
    auto next=SDL_OpenAudioDevice(selected,&spec);
    bool fallback=!requested.empty() && selected==SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK;
    if(!next && selected!=SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK){next=SDL_OpenAudioDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,&spec);fallback=true;}
    if(!next)return false;
    auto* stream=SDL_CreateAudioStream(&spec,&spec);
    if(!stream || !SDL_BindAudioStream(next,stream) || !SDL_ResumeAudioDevice(next)){
        if(stream)SDL_DestroyAudioStream(stream);
        SDL_CloseAudioDevice(next);return false;
    }
    const char* actual=SDL_GetAudioDeviceName(next);std::string name=actual?actual:"Standardausgabe";
    stop();device_=next;stream_=stream;output_name_=name;output_fallback_=fallback;
    devices=SDL_GetAudioPlaybackDevices(&count);
    for(int i=0;i<count;++i){const char* physical_name=SDL_GetAudioDeviceName(devices[i]);if(physical_name && name==physical_name){physical_device_=devices[i];break;}}
    SDL_free(devices);return true;
}

bool Music::device_removed(uint32_t id){
    if(id!=device_ && id!=physical_device_)return true;
    if(start())return true;
    stop();return false;
}

void Music::pause_output(bool paused){if(device_){if(paused)SDL_PauseAudioDevice(device_);else SDL_ResumeAudioDevice(device_);}}

void Music::stop() {
    physical_device_=0;output_name_.clear();
    if (stream_ != nullptr) {
        SDL_DestroyAudioStream(stream_);
        stream_ = nullptr;
    }
    if (device_ != 0) {
        SDL_CloseAudioDevice(device_);
        device_ = 0;
    }
}

const std::vector<int16_t>& Music::render(int frames) {
    if (frames<=0 || frames>44100) {buffer_.clear();return buffer_;}
    buffer_.assign(static_cast<size_t>(frames) * 2, 0);
    if(module_ != nullptr) {
        openmpt_module_ext_interface_interactive interactive{};
        auto* ext=static_cast<openmpt_module_ext*>(module_ext_);
        if(openmpt_module_ext_get_interface(ext,LIBOPENMPT_EXT_C_INTERFACE_INTERACTIVE,&interactive,sizeof(interactive)))
            interactive.set_channel_mute_status(ext,0,effects_.loaded() && !(effects_.music_mask()&1));
        openmpt_module_read_interleaved_stereo(
            static_cast<openmpt_module*>(module_), 44100, static_cast<size_t>(frames), buffer_.data());
    }
    if(effects_.loaded())effects_.mix(buffer_.data(),static_cast<unsigned>(frames),music_volume_,effect_volume_);
    else for(auto& sample:buffer_)sample=sample*music_volume_/100;
    for(auto& sample:buffer_)sample=muted_?0:sample*master_volume_/100;
    return buffer_;
}
void Music::pump(int frames) {
    render(frames);
    if (stream_ != nullptr && !buffer_.empty())
        SDL_PutAudioStreamData(stream_, buffer_.data(), static_cast<int>(buffer_.size()*sizeof(int16_t)));
}

bool Music::channel_muted(unsigned channel) const {
    if(!module_ext_)return false;
    openmpt_module_ext_interface_interactive interactive{};
    auto* ext=static_cast<openmpt_module_ext*>(module_ext_);
    return openmpt_module_ext_get_interface(ext,LIBOPENMPT_EXT_C_INTERFACE_INTERACTIVE,&interactive,sizeof(interactive)) &&
        interactive.get_channel_mute_status(ext,channel)==1;
}

double Music::rms(int frames) {
    if (module_ == nullptr) return 0.0;
    std::vector<int16_t> tmp(static_cast<size_t>(frames) * 2, 0);
    const size_t got = openmpt_module_read_interleaved_stereo(
        static_cast<openmpt_module*>(module_), 44100, static_cast<size_t>(frames),
        tmp.data());
    if (got == 0) return 0.0;
    double sum = 0.0;
    for (size_t i = 0; i < got * 2; ++i) {
        const double v = tmp[i] / 32768.0;
        sum += v * v;
    }
    return std::sqrt(sum / static_cast<double>(got * 2));
}

}  // namespace pinkie
