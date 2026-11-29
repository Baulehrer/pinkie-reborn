// Normal-level camera: linked 0x6da44..0x6db5a; limits from MAP_LOAD 0x6e320.
#pragma once
#include <algorithm>
#include <cstdint>
#include "original_random.hpp"
namespace pinkie {
struct Camera { int hs = 0; int vs = 0; };
struct CameraShake {
    uint16_t remaining=0,offset=0;
    void step(OriginalRandom& random){
        if(!remaining)return;
        if(!--remaining){offset=0;return;}
        offset=random.next()&3;
    }
    void apply(Camera& camera,OriginalRandom& random){const bool active=remaining!=0;step(random);if(active)camera.hs=static_cast<int16_t>(uint16_t(camera.hs)+offset);}
};
inline Camera camera_for(int player_px, int player_py, int columns, int rows) {
    // SUBI.W wraps before the signed clamp. Preserve that 68000 behavior.
    const int x = static_cast<int16_t>(static_cast<uint16_t>(player_px) - 208);
    const int y = static_cast<int16_t>(static_cast<uint16_t>(player_py) - 79);
    return {std::min(std::max(x, 0), columns * 16 - 321),
            std::min(std::max(y, 0), rows * 16 - 193)};
}
inline Camera viewport_camera(int player_px, int player_py, int columns, int rows) {
    const auto camera = camera_for(player_px, player_py, columns, rows);
    return {std::max(0, camera.hs), std::max(0, camera.vs)};
}
}
