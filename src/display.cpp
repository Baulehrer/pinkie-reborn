#include "display.hpp"
namespace pinkie {
namespace {
// Original 0x22e..0x24d; copied by 0x7c07e to Copper COLOR00..15.
constexpr std::array<uint16_t,16> hud_target={0x000,0x201,0x043,0x166,0x098,0xa44,0xc50,0xc66,0xe82,0xfa0,0xfb8,0xfd9,0xffe,0xfb8,0x043,0x011};
template<size_t N> uint16_t brighten_all(std::array<uint16_t,N>& colors,const std::array<uint16_t,N>& target) {
    bool changed=false;for(size_t i=0;i<N;++i)colors[i]=DisplayPalette::brighten(colors[i],target[i],changed);
    return changed?0xff00:0;
}
template<size_t N> uint16_t darken_all(std::array<uint16_t,N>& colors) {
    bool changed=false;for(auto& color:colors)color=DisplayPalette::darken(color,changed);
    return changed?0xff00:0;
}
}
uint16_t DisplayPalette::brighten(uint16_t color,uint16_t target,bool& changed) {
    uint16_t result=0;
    for(unsigned shift:{8u,4u,0u}) {
        uint16_t component=color&(15u<<shift);
        if(component!=(target&(15u<<shift))){component+=1u<<shift;changed=true;}
        result|=component;
    }
    return result;
}
uint16_t DisplayPalette::darken(uint16_t color,bool& changed) {
    uint16_t result=0;
    for(unsigned shift:{8u,4u,0u}) {
        uint16_t component=color&(15u<<shift);
        if(component){component-=1u<<shift;changed=true;}result|=component;
    }
    return result;
}
void DisplayPalette::reset(const Assets& assets) {reset(assets.palette());}
void DisplayPalette::reset(std::span<const Rgb> palette) {
    level.fill(0);hud.fill(0);level_dirty=hud_dirty=0xffff;
    for(size_t i=0;i<32;++i)target_[i]=((palette[i].r/17)<<8)|((palette[i].g/17)<<4)|(palette[i].b/17);
}
void DisplayPalette::step(uint32_t tick) {
    if(static_cast<int32_t>(tick)<=2)return;
    if(level_dirty)level_dirty=brighten_all(level,target_);
    if(hud_dirty)hud_dirty=brighten_all(hud,hud_target);
}
void DisplayPalette::fade_out(){level_dirty=darken_all(level);hud_dirty=darken_all(hud);}
Rgb DisplayPalette::color(int y,uint8_t pen) const {
    const auto word=y>=kHudPaletteY ? hud[pen&15] : y>=kPlayfieldY && y<kPlayfieldY+kPlayfieldH ? level[pen&31] : 0;
    return {uint8_t(((word>>8)&15)*17),uint8_t(((word>>4)&15)*17),uint8_t((word&15)*17)};
}
void convert_display(const Renderer& renderer,const DisplayPalette& palette,std::vector<uint32_t>& pixels) {
    const auto& pens=renderer.pens();pixels.resize(pens.size());
    for(size_t i=0;i<pens.size();++i) {
        const auto c=palette.color(i/renderer.width(),pens[i]);pixels[i]=(renderer.width()!=kScreenW || i%renderer.width()<kDisplayW)?((uint32_t(c.r)<<16)|(uint32_t(c.g)<<8)|c.b):0;
    }
}
}
