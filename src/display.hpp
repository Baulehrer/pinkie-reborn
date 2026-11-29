#pragma once
#include <array>
#include <span>
#include "render.hpp"
namespace pinkie {
// Copper 0x6: playfield DIWSTRT V=53; HUD restart V=247, BPL1=0x260.
constexpr int kDisplayW=0xb1+256-0x89; // DIWSTOP.H wraps bit 8
constexpr int kHudPaletteY=kPlayfieldY+247-53;
constexpr int kHudX=2*0x30+17-0x89; // DDFSTRT, pipeline, DIWSTRT.H
constexpr int kHudY=kHudPaletteY+(0x800-0x260)/160;
class DisplayPalette {
public:
    std::array<uint16_t,32> level{};
    std::array<uint16_t,16> hud{};
    uint16_t level_dirty=0xffff,hud_dirty=0xffff;
    void reset(const Assets& assets);
    void reset(std::span<const Rgb> palette);
    void step(uint32_t tick);
    void fade_out();
    Rgb color(int y,uint8_t pen) const;
    static uint16_t brighten(uint16_t color,uint16_t target,bool& changed);
    static uint16_t darken(uint16_t color,bool& changed);
private:
    std::array<uint16_t,32> target_{};
};
void convert_display(const Renderer& renderer,const DisplayPalette& palette,std::vector<uint32_t>& pixels);
}
