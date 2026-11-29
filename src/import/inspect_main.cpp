#include "disk_set.hpp"
#include <array>
#include <filesystem>
#include <fstream>
#include <iostream>
int main(int argc, char** argv) {
    using namespace pinkie::import;
    if(argc!=4) {
        std::cerr<<"Usage: pinkie-adf-check DISK.adf DISK.adf DISK.adf\n"
                    "Checks a complete Pinkie disk set without changing files.\n";
        return 2;
    }
    std::array<Bytes,3> images;std::array<AdfInput,3> inputs;
    for(int i=0;i<3;++i) {
        const auto path=std::filesystem::path(reinterpret_cast<const char8_t*>(argv[i+1]));std::error_code error;
        if(std::filesystem::file_size(path,error)!=901120 || error) {
            std::cerr<<argv[i+1]<<": expected an 880 KiB ADF file\n";return 1;
        }
        std::ifstream file(path,std::ios::binary);images[i].resize(901120);
        if(!file.read(reinterpret_cast<char*>(images[i].data()),images[i].size())) {
            std::cerr<<argv[i+1]<<": cannot read ADF\n";return 1;
        }
        inputs[i]={argv[i+1],images[i]};
    }
    DiskSet set;std::string error;
    if(!read_disk_set(inputs,set,error)) {std::cerr<<error<<'\n';return 1;}
    for(size_t i=0;i<3;++i)
        std::cout<<"Disk "<<i+1<<": "<<set.disks[i].source<<" ("<<set.disks[i].files.size()<<" files)\n";
    for(const auto& name : set.missing_optional)
        std::cout<<"Edition omits optional resource: "<<name<<'\n';
    std::cout<<"Complete disk set validated. Runtime asset conversion is not yet implemented.\n";
}
