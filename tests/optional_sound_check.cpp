#include "sfx.hpp"
#include "platform_paths.hpp"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
int main() {
    constexpr uint32_t base=0x871dc;
    std::vector<uint8_t> data(0x90166-base,0);
    auto put=[&](uint32_t address,uint32_t value) {
        for(int i=3;i>=0;--i){data[address-base+i]=value;value>>=8;}
    };
    put(base,0x873e0);data[4]=1;
    data[0x873e0-base]=3;data[0x873e1-base]=32;data[0x873e3-base]=10;
    data[0x873e4-base]=2;data[0x88306-base]=255;data[67*6+4]=64;
    const auto path=std::filesystem::temp_directory_path()/
        ("pinkie-optional-sound-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    struct Cleanup {std::filesystem::path path;~Cleanup(){std::error_code error;std::filesystem::remove(path,error);}} cleanup{path};
    {std::ofstream out(path,std::ios::binary);out.write(reinterpret_cast<const char*>(data.data()),data.size());if(!out)return 2;}
    auto check=[](bool ok){if(!ok)throw std::runtime_error("Optional sound check failed");};
    pinkie::SoundEffects effects,reference;std::string error;
    check(effects.load(pinkie::path_utf8(path),error) && reference.load(pinkie::path_utf8(path),error));
    auto same=[&]{check(effects.priority()==reference.priority() && effects.music_mask()==reference.music_mask() && effects.state()==reference.state());};
    effects.tick(61*6);reference.tick();same();check(effects.music_mask()==15);
    effects.reset();reference.reset();effects.tick(0);reference.tick(0);
    effects.tick(61*6);reference.tick();same();check(effects.priority()==1);
    effects.reset();effects.tick(67*6);check(effects.priority()==64 && effects.music_mask()==14);
    std::cout<<"Absent effects preserve music and active effects; explicit legacy mute remains unchanged\n";
}
