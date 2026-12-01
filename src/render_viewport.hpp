#pragma once
#include "camera.hpp"
namespace pinkie {
// Presentation-only geometry. Never pass this camera to simulation code.
struct RenderViewport {
    int width=320;
    Camera camera;
    int hud_offset=0;
    static RenderViewport level(Camera simulation,int columns,bool widescreen) {
        if(!widescreen || columns*16<456)return {320,simulation,0};
        return {456,{std::clamp(simulation.hs-68,0,columns*16-456),simulation.vs},68};
    }
};
}
