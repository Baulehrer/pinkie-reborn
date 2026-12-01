#pragma once
#include "camera.hpp"
namespace pinkie {
// Presentation-only geometry. Never pass this camera to simulation code.
struct RenderViewport {
    int width=320;
    Camera camera;
    int hud_offset=0;
    static RenderViewport boss(Camera actors,Camera background,int columns,bool widescreen) {
        const auto view=level(background,columns,widescreen);
        actors.hs+=view.camera.hs-background.hs;
        return {view.width,actors,view.hud_offset};
    }
    static RenderViewport level(Camera simulation,int columns,bool widescreen) {
        if(!widescreen || columns*16<456)return {320,simulation,0};
        return {456,{std::clamp(simulation.hs-68,0,columns*16-456),simulation.vs},68};
    }
};
}
