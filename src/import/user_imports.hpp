#pragma once
#include "adf.hpp"
#include <filesystem>
namespace pinkie::import {
// Folder of the imports, saved games and settings.
std::filesystem::path user_data_root();
void set_user_data_root(std::filesystem::path root);
std::vector<std::filesystem::path> imported_asset_paths(const std::filesystem::path& root);
std::filesystem::path new_import_destination(const std::filesystem::path& root);
// Reads one ADF. Throws std::runtime_error if it is not an 880 KiB image.
Bytes read_disk_image(const std::filesystem::path& path);
bool import_adf_paths(const std::vector<std::filesystem::path>& paths,
                      const std::filesystem::path& destination,std::string& error);
}
