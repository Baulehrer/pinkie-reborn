#include "world_resources.hpp"
#include "platform_paths.hpp"
#include "install_resources.hpp"
#include <fstream>
#include <iostream>
int main(int argc,char** argv) {
    using namespace pinkie::import;
    if(argc!=6 || std::string(argv[1])!="--output") {
        std::cerr<<"Usage: pinkie-import --output NEW_FOLDER DISK.adf DISK.adf DISK.adf\n"
                    "Imports local game data without modifying disks or replacing an existing folder.\n"
                    "Original/PDY/Backlash/Mailman layouts are supported; RNX graphics are pending.\n";return argc==2 && std::string(argv[1])=="--help"?0:2;
    }
    try {
        std::array<Bytes,3> images;std::array<AdfInput,3> inputs;
        for(int i=0;i<3;++i) {
            const std::filesystem::path path(reinterpret_cast<const char8_t*>(argv[i+3]));
            if(std::filesystem::file_size(path)!=901120)throw std::runtime_error("Expected an 880 KiB ADF");
            std::ifstream in(path,std::ios::binary);images[i].resize(901120);
            if(!in.read(reinterpret_cast<char*>(images[i].data()),images[i].size()))throw std::runtime_error("Cannot read "+pinkie::path_utf8(path));
            inputs[i]={argv[i+3],images[i]};
        }
        DiskSet disks;Files resources;std::string error;
        if(!read_disk_set(inputs,disks,error) || !convert_gameplay_resources(disks,resources,error))throw std::runtime_error(error);
        const std::filesystem::path destination(reinterpret_cast<const char8_t*>(argv[2]));
        if(!install_resource_tree(resources,destination,error))throw std::runtime_error(error);
        std::cout<<"Imported "<<resources.size()<<" runtime files into "<<pinkie::path_utf8(destination)<<"\n";
    } catch(const std::exception& e) {std::cerr<<"Import failed: "<<e.what()<<'\n';return 1;}
}
