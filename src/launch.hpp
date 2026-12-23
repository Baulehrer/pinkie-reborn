// How a game begins: from the menus, or at a certain place for tests.
#pragma once

#include "flow.hpp"
#include "game_data.hpp"

#include <string>

namespace pinkie {

struct Launch {
    enum class Where { level, map, title, presentation, campaign };  // campaign: a new game, as from the title
    Where where=Where::campaign;
    std::string level;      // empty: the first one
    unsigned upgrades=0;
    bool skip_intro=false;  // without the arrival through the portal
    bool linear=false;      // from level to level, without the maps
    bool shop_room=false;
};

bool start(Game& game,const GameData& data,const Launch& launch,std::string& error);

}  // namespace pinkie
