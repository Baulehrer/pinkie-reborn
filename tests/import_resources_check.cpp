#include "import/world_resources.hpp"
#include "import/game_hunks.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
using namespace pinkie::import;
Bytes read(const std::filesystem::path& path) {
    std::ifstream file(path,std::ios::binary);
    if(!file)throw std::runtime_error("Cannot read "+path.string());
    return Bytes(std::istreambuf_iterator<char>(file),{});
}
int main(int argc,char** argv) {
    if(argc!=5) {std::cerr<<"Usage: pinkie-import-resources-check DISK.adf DISK.adf DISK.adf PRIVATE_REFERENCE_ASSETS\n";return 2;}
    try {
        std::array<Bytes,3> bytes;std::array<AdfInput,3> inputs;
        for(int i=0;i<3;++i) {
            std::filesystem::path path(reinterpret_cast<const char8_t*>(argv[i+1]));
            if(std::filesystem::file_size(path)!=901120)throw std::runtime_error("Expected 880 KiB ADF");
            bytes[i]=read(path);inputs[i]={argv[i+1],bytes[i]};
        }
        DiskSet disks;Files files;std::string error;
        if(!read_disk_set(inputs,disks,error) || !convert_gameplay_resources(disks,files,error))throw std::runtime_error(error);
        const std::filesystem::path reference(reinterpret_cast<const char8_t*>(argv[4]));
        auto bank=link_game_hunks(disks.game);
        bank.insert(bank.begin(),{'P','K','O','D'});
        if(files.at("s1/engine.bin")!=bank)throw std::runtime_error("Original data bank differs from linked disk data");
        for(const auto& [name,data]:files) {
            if(name=="s1/engine.bin")continue;
            if(data!=read(reference/name))throw std::runtime_error("Resource differs from reference: "+name);
        }
        for(const auto& entry:std::filesystem::recursive_directory_iterator(reference)) {
            if(!entry.is_regular_file())continue;
            const auto extension=entry.path().extension();
            if(extension!=".bin" && extension!=".raw" && extension!=".MOD")continue;
            const auto name=std::filesystem::relative(entry.path(),reference).generic_string();
            if(!files.contains(name))throw std::runtime_error("Runtime resource missing from conversion: "+name);
        }
        std::cout<<files.size()<<" resources match byte for byte\n";
    } catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}
