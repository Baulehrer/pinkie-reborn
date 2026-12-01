// Dynamic 320x16 window in the original 33-row HUD; see display.hpp.
#pragma once
#include <array>
#include <cstdint>
#include "render.hpp"
#include "display.hpp"
namespace pinkie {
struct Hud {
    std::array<uint8_t,2560> buffer{};
    std::array<uint8_t,6> stages{};
    uint16_t displayed_air=4;
    bool lives_dirty=true;
    uint32_t displayed_score=0xffffffff;
    void reset();
    void step(int& lives,uint32_t score,uint16_t air,uint32_t tick);
private:
    void icon(unsigned slot,unsigned stage);
};
void draw_hud(Renderer& renderer,const Hud& hud,int offset=0);
} // namespace pinkie
