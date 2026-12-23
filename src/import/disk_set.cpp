#include "disk_set.hpp"
#include "rnc.hpp"
#include <stdexcept>
namespace pinkie::import {
namespace {
bool rnc(std::span<const uint8_t> data) {
    return data.size() >= 3 && data[0]=='R' && data[1]=='N' && data[2]=='C';
}
void require_file(const Files& files, const std::string& name) {
    auto it=files.find(name);
    if(it==files.end() || it->second.empty()) throw std::runtime_error("Missing game file: " + name);
}
int role(const Files& files) {
    const std::array<bool,3> matches{
        files.contains("s1l10.obj"),
        files.contains("sect2_1") || files.contains("sect3_1"),
        files.contains("sect4_1") || files.contains("sect5_1")};
    int result=-1;
    for(int i=0;i<3;++i) if(matches[i]) {
        if(result!=-1) throw std::runtime_error("Ambiguous game disk contents");
        result=i;
    }
    if(result<0) throw std::runtime_error("Not a recognized Pinkie game disk");
    return result;
}
void validate(const Files& files, int index) {
    const int first=index==0 ? 1 : index==1 ? 2 : 4;
    const int last=index==0 ? 1 : first+1;
    for(int world=first;world<=last;++world) {
        const auto w=std::to_string(world);
        require_file(files,"sect"+w+"_1");
        require_file(files,"world"+w+".mod");
        require_file(files,"w"+w+"boss.mod");
        require_file(files,"l"+w+"select");
        for(int level=1;level<=10;++level) {
            const auto base="s"+w+"l"+(level<10 ? "0" : "")+std::to_string(level);
            for(const auto* extension : {".map", ".obj", ".lst"}) require_file(files,base+extension);
        }
        if(world<5) {
            if(world!=3) require_file(files,"s"+w+"spr16");
            require_file(files,"s"+w+"spr32");
            require_file(files,"s"+w+"spr48");
        }
    }
    if(index==0 && !files.contains("pinkyrun.dem") && !files.contains("pinkyrun") && !files.contains("pinkyrun.deml"))
        throw std::runtime_error("Missing Pinkie game executable");
    if(index==0) for(const auto* name : {
        "title","dds","swg","king1","bigdelta","plntscn","big","big.map",
        "shop.col","shop.map","shop.obj","shoppic","intro.mod",
        "endblocks","endgame.map","endgame.obj"}) require_file(files,name);
    if(index==1) for(const auto* name : {"big2.map","big3.map","boss2","totem"}) require_file(files,name);
    if(index==2) for(const auto* name : {"big4.map","big5.map","brain","snowman"}) require_file(files,name);
    // Validate every root-level compressed resource, including each BIGDELTA
    // frame. Subdirectories contain boot/trainer utilities and are not imported.
    for(const auto& [name,bytes] : files) {
        if(name.find('/')!=std::string::npos || !rnc(bytes)) continue;
        std::string error;
        if(name=="bigdelta") {
            std::vector<RncRecord> records;
            if(!unpack_rnc_archive(bytes,records,error)) throw std::runtime_error(name+": "+error);
            for(const auto& record : records) {
                Bytes decoded;
                if(!decode_resource(record.data,decoded,error))throw std::runtime_error(name+": "+error);
            }
        } else {
            Bytes decoded;
            if(!decode_resource(bytes,decoded,error))throw std::runtime_error(name+": "+error);
        }
    }
}
}
bool decode_resource(std::span<const uint8_t> input, Bytes& output, std::string& error) {
    Bytes current(input.begin(),input.end());
    for(int depth=0;rnc(current);++depth) {
        if(depth==8) {error="Too many nested RNC layers";return false;}
        Bytes next;size_t consumed=0;
        if(!unpack_rnc(current,next,consumed,error)) return false;
        // Word-alignment padding is allowed; another frame is an archive.
        if(consumed!=current.size() && !(current.size()==consumed+1 && current.back()==0)) {
            error="RNC resource contains trailing data; decode archive records separately";return false;
        }
        current=std::move(next);
    }
    output=std::move(current);error.clear();return true;
}
const Bytes* find_shared_resource(const DiskSet& set, const std::string& name) {
    for(const auto& disk : set.disks) {
        auto it=disk.files.find(name);
        if(it!=disk.files.end() && !it->second.empty()) return &it->second;
    }
    return nullptr;
}
int identify_disk(std::span<const uint8_t> image, std::string& error) {
    try {
        Files files;
        if(!read_adf(image,files,error)) return 0;
        const int index=role(files);
        validate(files,index);
        error.clear();return index+1;
    } catch(const std::exception& e) {error=e.what();return 0;}
}
bool read_disk_set(std::span<const AdfInput> inputs, DiskSet& output, std::string& error) {
    try {
        if(inputs.size()!=3) throw std::runtime_error("Select all three Pinkie game disks");
        DiskSet parsed;std::array<bool,3> found{};
        for(const auto& input : inputs) {
            Files files;std::string why;
            if(!read_adf(input.bytes,files,why)) throw std::runtime_error(input.name+": "+why);
            int index;
            try {index=role(files);validate(files,index);}
            catch(const std::exception& e) {throw std::runtime_error(input.name+": "+e.what());}
            if(found[index]) throw std::runtime_error("Duplicate game disk "+std::to_string(index+1)+": "+input.name);
            found[index]=true;parsed.disks[index]={input.name,std::move(files)};
        }
        const auto& first=parsed.disks[0].files;
        const Bytes* program=nullptr;
        for(const auto* name : {"pinkyrun.dem","pinkyrun","pinkyrun.deml"}) {
            auto it=first.find(name);
            if(it!=first.end()) {program=&it->second;break;}
        }
        std::string why;
        if(!program || !read_game_hunks(*program,parsed.game,why))
            throw std::runtime_error("Game program: "+why);
        for(const auto* name : {"mill","shop.mod","select.mod"}) {
            if(!find_shared_resource(parsed,name)) parsed.missing_optional.emplace_back(name);
        }
        output=std::move(parsed);error.clear();return true;
    } catch(const std::exception& e) {error=e.what();return false;}
}
}
