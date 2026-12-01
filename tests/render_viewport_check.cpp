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
    pinkie::Renderer renderer(456);renderer.put_pixel(455,255,1);renderer.put_pixel(456,255,2);
    check(renderer.pens().size()==456*256 && renderer.pens().back()==1);
    pinkie::DisplayPalette palette;std::vector<uint32_t> pixels;
    pinkie::convert_display(renderer,palette,pixels);check(pixels.size()==456*256);
}
