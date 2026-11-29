#include "platform_paths.hpp"
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
namespace pinkie {
std::filesystem::path environment_path(const char* name) {
    const std::wstring key(name,name+std::char_traits<char>::length(name));
    const auto size=GetEnvironmentVariableW(key.c_str(),nullptr,0);
    if(!size)return {};
    std::wstring value(size,L'\0');const auto length=GetEnvironmentVariableW(key.c_str(),value.data(),size);
    if(!length || length>=size)return {};
    value.resize(length);return std::filesystem::path(value);
}
bool replace_windows_file(const std::filesystem::path& source,const std::filesystem::path& destination) {
    return MoveFileExW(source.c_str(),destination.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=0;
}
}
#endif
