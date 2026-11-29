#pragma once
#include "adf.hpp"
#include <filesystem>
namespace pinkie::import {
// Install a complete converted tree into a new destination. Existing paths are
// rejected, preserving previous imports. Temporary data is removed on failure.
bool install_resource_tree(const Files& files,const std::filesystem::path& destination,std::string& error);
}
