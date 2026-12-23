#include "game_data.hpp"

#include "import/user_imports.hpp"
#include "platform_paths.hpp"

#include <SDL3/SDL_filesystem.h>
#include <algorithm>
#include <cstring>

namespace pinkie {
namespace {

bool holds_levels(const std::filesystem::path& folder) {
    std::error_code error;
    return std::filesystem::is_regular_file(folder/"levels.bin",error);
}

}  // namespace

bool GameData::load(const std::filesystem::path& first,std::vector<std::filesystem::path> others,bool neighbours,std::string& error) {
    levels_.clear();others_.clear();
    if(!base_.load(first,error)) {error="assets ("+path_utf8(first)+"): "+error;return false;}
    if(neighbours && others.empty()) {
        const auto parent=first.parent_path();
        for(int section=2;section<=5;++section)others.push_back(parent/("s"+std::to_string(section)));
        for(int section=1;section<=5;++section)others.push_back(parent/("boss"+std::to_string(section)));
        others.push_back(parent/"ending");
        std::erase_if(others,[](const auto& folder) {return !holds_levels(folder);});
    }
    others_.resize(others.size());
    if(!append(base_,error))return false;
    for(size_t i=0;i<others.size();++i) {
        if(!others_[i].load(others[i],error)) {error="assets ("+path_utf8(others[i])+"): "+error;return false;}
        if(!append(others_[i],error))return false;
    }
    return true;
}

bool GameData::append(const Assets& pack,std::string& error) {
    for(size_t i=0;i<pack.level_count();++i) {
        const auto& name=pack.level_at(i)->name;
        if(const auto known=find(name)) {
            error="duplicate level "+name+" in "+path_utf8(levels_[*known].pack->directory())+" and "+path_utf8(pack.directory());
            return false;
        }
        levels_.push_back({&pack,i});
    }
    return true;
}

std::optional<size_t> GameData::find(const std::string& level) const {
    for(size_t i=0;i<levels_.size();++i)if(levels_[i].pack->level_at(levels_[i].index)->name==level)return i;
    return std::nullopt;
}

std::filesystem::path find_game_data() {
    if(auto given=environment_path("PINKIE_ASSETS");!given.empty())return given;
    auto candidates=import::imported_asset_paths(import::user_data_root());
    if(const char* base=SDL_GetBasePath())candidates.push_back(utf8_path(base)/PINKIE_RELATIVE_ASSETS);
    candidates.push_back(import::user_data_root()/"assets/s1");
    candidates.push_back(utf8_path(PINKIE_INSTALLED_ASSETS));
    if(std::strlen(PINKIE_DEFAULT_ASSETS)!=0)candidates.push_back(utf8_path(PINKIE_DEFAULT_ASSETS));
    const auto found=std::find_if(candidates.begin(),candidates.end(),holds_levels);
    return (found!=candidates.end()?*found:candidates.front()).lexically_normal();
}

}  // namespace pinkie
