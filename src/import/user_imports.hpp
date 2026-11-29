#pragma once
#include "adf.hpp"
#include <filesystem>
namespace pinkie::import {
std::filesystem::path user_data_root();
std::vector<std::filesystem::path> imported_asset_paths(const std::filesystem::path& root);
std::filesystem::path new_import_destination(const std::filesystem::path& root);
// Selection is transactional; duplicate paths are ignored, at most three disks.
bool select_adfs(std::vector<std::filesystem::path>& selection,
                 const std::vector<std::filesystem::path>& added,bool replace,std::string& error);
bool import_adf_paths(const std::vector<std::filesystem::path>& paths,
                      const std::filesystem::path& destination,std::string& error);
}
