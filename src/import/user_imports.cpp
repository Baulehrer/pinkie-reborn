#include "user_imports.hpp"
#include "platform_paths.hpp"
#include "world_resources.hpp"
#include "install_resources.hpp"
#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <random>
#include <sstream>
#include <stdexcept>
namespace pinkie::import {
std::filesystem::path user_data_root() {
    auto env=[](const char* name) {return pinkie::environment_path(name);};
    if(auto path=env("XDG_DATA_HOME");!path.empty())return path/"pinkie";
#ifdef _WIN32
    if(auto path=env("APPDATA");!path.empty())return path/"pinkie-reborn";
#else
    if(auto path=env("HOME");!path.empty())return path/".local/share/pinkie";
#endif
    return {};
}
std::vector<std::filesystem::path> imported_asset_paths(const std::filesystem::path& root) {
    std::vector<std::filesystem::path> paths;std::error_code error;
    if(root.empty() || !std::filesystem::is_directory(root/"imports",error))return paths;
    std::filesystem::directory_iterator iterator(root/"imports",error),end;
    while(!error && iterator!=end) {
        const auto& entry=*iterator;const auto name=entry.path().filename().string();
        if(name.starts_with("import-") && name.size()>7 && name.size()<80 &&
           std::all_of(name.begin()+7,name.end(),[](char c){return (c>='0'&&c<='9')||c=='-';}) &&
           entry.is_directory(error) && std::filesystem::is_regular_file(entry.path()/"s1/levels.bin",error))paths.push_back(entry.path()/"s1");
        iterator.increment(error);
    }
    std::sort(paths.begin(),paths.end(),std::greater<>());return paths;
}
std::filesystem::path new_import_destination(const std::filesystem::path& root) {
    if(root.empty())throw std::runtime_error("Cannot find a writable game data location");
    const auto milliseconds=std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
    std::ostringstream name;name<<"import-"<<std::setw(20)<<std::setfill('0')<<milliseconds<<'-'<<std::random_device{}();
    return root/"imports"/name.str();
}
bool select_adfs(std::vector<std::filesystem::path>& selection,const std::vector<std::filesystem::path>& added,bool replace,std::string& error) {
    try {
        auto parsed=replace?std::vector<std::filesystem::path>{}:selection;
        for(const auto& path:added) {
            const auto normalized=std::filesystem::canonical(path);
            if(std::find(parsed.begin(),parsed.end(),normalized)!=parsed.end())continue;
            if(!std::filesystem::is_regular_file(normalized) || std::filesystem::file_size(normalized)!=901120)
                throw std::runtime_error("Bitte eine 880-KiB-ADF-Datei auswählen.");
            if(parsed.size()==3)throw std::runtime_error("Bitte genau drei verschiedene Disketten auswählen.");
            parsed.push_back(normalized);
        }
        selection=std::move(parsed);error.clear();return true;
    } catch(const std::exception& e) {error=e.what();return false;}
}
bool import_adf_paths(const std::vector<std::filesystem::path>& paths,const std::filesystem::path& destination,std::string& error) {
    try {
        if(paths.size()!=3)throw std::runtime_error("Bitte alle drei Disketten auswählen.");
        std::array<Bytes,3> bytes;std::array<AdfInput,3> inputs;
        for(size_t i=0;i<3;++i) {
            if(std::filesystem::file_size(paths[i])!=901120)throw std::runtime_error("Die ausgewählte ADF-Datei hat eine ungültige Größe.");
            std::ifstream in(paths[i],std::ios::binary);bytes[i].resize(901120);
            if(!in.read(reinterpret_cast<char*>(bytes[i].data()),bytes[i].size()))throw std::runtime_error("Die Diskette konnte nicht gelesen werden.");
            const auto name=paths[i].filename().u8string();inputs[i]={std::string(name.begin(),name.end()),bytes[i]};
        }
        DiskSet disks;Files resources;
        if(!read_disk_set(inputs,disks,error) || !convert_gameplay_resources(disks,resources,error))return false;
        std::filesystem::create_directories(destination.parent_path());
        return install_resource_tree(resources,destination,error);
    } catch(const std::exception& e) {error=e.what();return false;}
}
}
