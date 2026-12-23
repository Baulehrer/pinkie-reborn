#pragma once
#include "flow.hpp"
namespace pinkie {
struct MapOverview {
    bool eggs=false;    // a list of the rescued eggs beside the map
    bool german=true;   // language of the texts the port adds
};
void draw_map_screen(const Game& game,std::vector<uint32_t>& pixels,const MapOverview& options={});
void draw_ending_message(const Game& game,std::vector<uint32_t>& pixels);
}
