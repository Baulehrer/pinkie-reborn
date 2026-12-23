#include "launch.hpp"

namespace pinkie {

bool start(Game& game,const GameData& data,const Launch& launch,std::string& error) {
    size_t index=0;
    if(!launch.level.empty()) {
        const auto found=data.find(launch.level);
        if(!found) {error="level "+launch.level+" not found";return false;}
        index=*found;
    }
    if(!game.start_catalog(data.base(),data.levels(),index,!launch.skip_intro,static_cast<uint16_t>(launch.upgrades))) {
        error="the first level cannot be started";return false;
    }
    game.map_enabled=!launch.linear;
    game.shop_room_controls=launch.shop_room;
    if(launch.where==Launch::Where::title || launch.where==Launch::Where::presentation) {
        if(!(launch.where==Launch::Where::title?game.open_title():game.open_presentation())) {
            error="requested title/presentation artwork missing from base assets";return false;
        }
        game.shop_room_controls=true;
    }
    if(launch.where==Launch::Where::campaign) {
        game.shop_room_controls=true;
        if(!game.start_from_menu()) {error="the first world is missing";return false;}
    }
    if(launch.where==Launch::Where::map) {
        game.open_map();
        if(!game.map_open) {error="level "+game.level_name()+" has no map route";return false;}
    }
    return true;
}

}  // namespace pinkie
