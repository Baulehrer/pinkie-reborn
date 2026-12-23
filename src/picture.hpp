// Everything the game shows, as one picture of 320x256 pixels, or 400x256 where there is more to see.
#pragma once

#include "flow.hpp"
#include "map_screen.hpp"
#include "render.hpp"

#include <cstdint>
#include <vector>

namespace pinkie {

class Picture {
public:
    void draw(const Game& game,bool wide,const MapOverview& overview={});
    int width() const {return renderer_.width();}
    static constexpr int height() {return kScreenH;}
    // The part that is in use, without the empty edges.
    struct Area {int x=0,y=0,width=kScreenW,height=kScreenH;};
    const Area& area() const {return area_;}
    const std::vector<uint32_t>& pixels() const {return pixels_;}  // 0x00RRGGBB

private:
    void paint(const Game& game,bool wide,const MapOverview& overview);
    Area area_;
    Renderer renderer_;
    std::vector<uint32_t> pixels_=std::vector<uint32_t>(static_cast<size_t>(kScreenW)*kScreenH);
};

}  // namespace pinkie
