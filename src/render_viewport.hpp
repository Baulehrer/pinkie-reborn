#pragma once
#include "camera.hpp"
namespace pinkie {
// Presentation-only geometry. Never pass this camera to simulation code.
struct RenderViewport {
    static constexpr int kWide=400;    // with 224 lines, 16:9
    static constexpr int kSide=48;     // more on each side than the 304 columns of the original
    int width=320;
    Camera camera;
    int hud_offset=0;
    static RenderViewport boss(Camera actors,Camera background,int columns,bool widescreen) {
        const auto view=level(background,columns,widescreen);
        actors.hs+=view.camera.hs-background.hs;
        return {view.width,actors,view.hud_offset};
    }
    static RenderViewport level(Camera simulation,int columns,bool widescreen) {
        if(!widescreen || columns*16<kWide)return {320,simulation,0};
        return {kWide,{std::clamp(simulation.hs-kSide,0,columns*16-kWide),simulation.vs},kSide};
    }
};
}
