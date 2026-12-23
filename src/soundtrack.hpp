// Chooses the original music and effects for what the game shows, and plays them.
#pragma once

#include "assets.hpp"
#include "audio.hpp"
#include "flow.hpp"

#include <filesystem>
#include <memory>

namespace pinkie {

struct SoundSettings {
    int volume=80,music=100,effects=100;  // 0..100
    int stereo=100;                       // width of the music, 0..100
    int profile=0;                        // as in Music::set_sound_profile
};

class Soundtrack {
public:
    void apply(const SoundSettings& settings);
    // After every tick of the game.
    void tick(const Game& game,bool moved);
    void pause(bool paused);
    void stop();
    void device_removed(uint32_t id);
    void device_added();

private:
    struct Scene {
        const Assets* pack=nullptr;
        size_t level=0;
        bool shop=false,selection=false,title=false,password=false,alternate=false;
        bool operator==(const Scene&) const=default;
    };
    static Scene scene_of(const Game& game);
    static std::filesystem::path module_for(const Game& game,const Scene& scene);
    void play(const Game& game,const Scene& scene);
    SoundSettings settings_;
    Scene scene_;
    std::unique_ptr<Music> music_;
};

}  // namespace pinkie
