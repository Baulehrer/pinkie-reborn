// The imported data of the game: the pack of world 1 and everything beside it, as one list of levels.
#pragma once

#include "assets.hpp"
#include "flow.hpp"

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace pinkie {

class GameData {
public:
    GameData()=default;
    GameData(const GameData&)=delete;  // the list points into the packs
    GameData& operator=(const GameData&)=delete;

    // Without given packs, those beside the first one are taken: worlds 2 to 5, bosses and ending.
    bool load(const std::filesystem::path& first,std::vector<std::filesystem::path> others,bool neighbours,std::string& error);

    const Assets& base() const {return base_;}
    const std::vector<LevelSource>& levels() const {return levels_;}
    std::optional<size_t> find(const std::string& level) const;

private:
    bool append(const Assets& pack,std::string& error);
    Assets base_;
    std::vector<Assets> others_;
    std::vector<LevelSource> levels_;
};

// The newest import, or data installed together with the program. May not exist.
std::filesystem::path find_game_data();

}  // namespace pinkie
