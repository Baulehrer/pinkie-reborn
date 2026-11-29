#pragma once
#include <cstdlib>
#include <filesystem>
#include <string>
#include <string_view>
namespace pinkie {
inline std::filesystem::path utf8_path(std::string_view value) {
    if(value.empty())return {};
    return std::filesystem::path(reinterpret_cast<const char8_t*>(value.data()),reinterpret_cast<const char8_t*>(value.data()+value.size()));
}
inline std::string path_utf8(const std::filesystem::path& path) {
    const auto value=path.u8string();return std::string(value.begin(),value.end());
}
#ifdef _WIN32
std::filesystem::path environment_path(const char* name);
bool replace_windows_file(const std::filesystem::path& source,const std::filesystem::path& destination);
#else
inline std::filesystem::path environment_path(const char* name) {
    const auto* value=std::getenv(name);return value&&*value?std::filesystem::path(value):std::filesystem::path{};
}
#endif
}
