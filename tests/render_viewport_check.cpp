#include "render_viewport.hpp"
#include "render.hpp"
#include "display.hpp"
#include <stdexcept>
int main(){
    auto check=[](bool ok){if(!ok)throw std::runtime_error("viewport regression");};
    using pinkie::RenderViewport;
    check(RenderViewport::level({100,12},100,false).camera.hs==100);
    check(RenderViewport::level({100,12},20,true).width==320);
    const auto middle=RenderViewport::level({200,12},100,true);
    check(middle.width==456 && middle.camera.hs==132 && middle.camera.vs==12 && middle.hud_offset==68);
    check(RenderViewport::level({0,0},100,true).camera.hs==0);
    check(RenderViewport::level({1500,0},100,true).camera.hs==1144);
    for(int background:{0,400,1599}){
        const pinkie::Camera actors{640,32};
        const auto bg=RenderViewport::level({background,48},120,true);
        const auto boss=RenderViewport::boss(actors,{background,48},120,true);
        check(boss.width==456 && boss.camera.vs==32);
        check(boss.camera.hs-actors.hs==bg.camera.hs-background);
        const auto original=RenderViewport::boss(actors,{background,48},120,false);
        check(original.width==320 && original.camera.hs==actors.hs);
    }
    pinkie::Renderer renderer(456);renderer.put_pixel(455,255,1);renderer.put_pixel(456,255,2);
    check(renderer.pens().size()==456*256 && renderer.pens().back()==1);
    pinkie::Assets assets;pinkie::Frame frame;
    frame.width=4;frame.height=2;frame.pens={1,0,2,3,4,5,6,7};
    renderer.clear();renderer.draw_sprite(assets,frame,454,254);
    check(renderer.pens()[254*456+454]==1 && renderer.pens()[254*456+455]==0);
    check(renderer.pens()[255*456+454]==4 && renderer.pens()[255*456+455]==5);
    check(renderer.pens()[255*456]==0); // No row wrapping at the right edge.
    renderer.clear();renderer.put_pixel(455,255,1);
    pinkie::DisplayPalette palette;palette.hud[1]=0xf00;std::vector<uint32_t> pixels;
    pinkie::convert_display(renderer,palette,pixels);check(pixels.size()==456*256 && pixels.back()==0xff0000);
    pinkie::Renderer original;original.put_pixel(319,255,1);
    pinkie::convert_display(original,palette,pixels);check(pixels.back()==0);
    check(RenderViewport::level({100,12},28,true).width==320);
    check(RenderViewport::level({100,12},29,true).camera.hs==8);
}
