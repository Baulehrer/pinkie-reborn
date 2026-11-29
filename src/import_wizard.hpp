#pragma once
#include <filesystem>
#include <string>
namespace pinkie {
// Opens the graphical importer. Returns s1 path on success, empty on cancellation.
std::filesystem::path run_import_wizard(std::string* error=nullptr);
}
