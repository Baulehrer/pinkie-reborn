#include "import/disk_set.hpp"
#include "import/world_resources.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
using namespace pinkie::import;
struct Candidate {std::string name;Bytes data;size_t role;};
int main(int argc,char** argv) {
    if(argc<2) {std::cerr<<"Usage: pinkie-import-corpus-check PRIVATE_ADF_DIRECTORY [...]\n";return 2;}
    try {
        std::vector<Candidate> corpus;
        for(int argument=1;argument<argc;++argument) {
            const std::filesystem::path directory(reinterpret_cast<const char8_t*>(argv[argument]));
            for(const auto& item : std::filesystem::recursive_directory_iterator(directory)) {
                if(!item.is_regular_file() || item.path().extension()!=".adf")continue;
                if(item.file_size()!=901120)throw std::runtime_error("Unexpected ADF size: "+item.path().string());
                std::ifstream file(item.path(),std::ios::binary);Bytes bytes(901120);
                if(!file.read(reinterpret_cast<char*>(bytes.data()),bytes.size()))throw std::runtime_error("Cannot read ADF");
                Files files;std::string error;
                if(!read_adf(bytes,files,error))throw std::runtime_error(item.path().string()+": "+error);
                size_t role=files.contains("s1l10.obj")?0:files.contains("sect2_1")?1:2;
                corpus.push_back({item.path().string(),std::move(bytes),role});
            }
        }
        std::array<const Candidate*,3> baseline{};
        for(const auto& disk : corpus)baseline[disk.role]=&disk;
        for(auto disk : baseline)if(!disk)throw std::runtime_error("Corpus needs at least one disk of each role");
        size_t complete=0;
        for(const auto& disk : corpus) {
            auto selected=baseline;selected[disk.role]=&disk;
            std::array<AdfInput,3> inputs;
            for(size_t i=0;i<3;++i)inputs[i]={selected[2-i]->name,selected[2-i]->data};
            DiskSet output;std::string error;
            if(!read_disk_set(inputs,output,error))throw std::runtime_error(error);
            for(int section=1;section<=5;++section)for(int level=1;level<=10;++level) {
                const auto name="S"+std::to_string(section)+"L"+(level<10?"0":"")+std::to_string(level);
                const auto& files=output.disks[section==1?0:section<4?1:2].files;
                Bytes record;
                if(!convert_level(files,name,record,error))throw std::runtime_error(disk.name+": "+error);
            }
            // Validate graphics, audio and presentation as well as level records.
            Files resources;
            if(!convert_gameplay_resources(output,resources,error))throw std::runtime_error(disk.name+": "+error);
            if(resources.size()!=143 || !resources.contains("s1/engine.bin"))throw std::runtime_error("Incomplete runtime resource set");
            ++complete;
        }
        std::cout<<corpus.size()<<" ADF variants validated in shuffled complete sets; all 50 level records converted per set\n";
        std::cout<<complete<<" complete 143-file resource conversions passed\n";
        return 0;
    } catch(const std::exception& error) {std::cerr<<error.what()<<'\n';return 1;}
}
