#include "adf.hpp"
#include <algorithm>
#include <array>
#include <cctype>
#include <functional>
#include <set>
#include <stdexcept>
namespace pinkie::import {
namespace {
struct Disk {
    std::span<const uint8_t> data;
    uint32_t word(size_t offset)const{
        if(offset>data.size() || data.size()-offset<4)throw std::runtime_error("Truncated ADF structure");
        return (uint32_t(data[offset])<<24)|(uint32_t(data[offset+1])<<16)|(uint32_t(data[offset+2])<<8)|data[offset+3];
    }
    size_t block(uint32_t index)const{
        if(index<2 || index>=data.size()/512)throw std::runtime_error("Invalid ADF block reference");
        return size_t(index)*512;
    }
    void checksum(size_t offset)const{
        uint32_t total=0;for(size_t i=0;i<512;i+=4)total+=word(offset+i);
        if(total)throw std::runtime_error("Damaged ADF block checksum");
    }
};
}
bool read_adf(std::span<const uint8_t> image,Files& files,std::string& error){
    try{
        if(image.size()!=901120 || image[0]!='D'||image[1]!='O'||image[2]!='S'||image[3]>1)
            throw std::runtime_error("Expected a logical 880 KiB Amiga DOS OFS/FFS ADF");
        const Disk disk{image};const bool ffs=image[3]&1;
        const auto root=disk.word(8)?disk.word(8):880;
        Files parsed;std::set<uint32_t> headers,used_data;
        std::function<void(uint32_t,const std::string&)> directory;
        directory=[&](uint32_t index,const std::string& prefix){
            const auto base=disk.block(index);disk.checksum(base);
            if(disk.word(base)!=2 || (int32_t(disk.word(base+508))!=1 && int32_t(disk.word(base+508))!=2))throw std::runtime_error("Invalid ADF directory");
            for(size_t bucket=0;bucket<72;++bucket){
                auto entry=disk.word(base+24+bucket*4);
                while(entry){
                    if(!headers.insert(entry).second)throw std::runtime_error("Cyclic or shared ADF file header");
                    const auto at=disk.block(entry);disk.checksum(at);
                    if(disk.word(at)!=2)throw std::runtime_error("Invalid ADF file header");
                    const unsigned length=image[at+432];if(!length||length>30)throw std::runtime_error("Invalid ADF file name");
                    std::string name;for(unsigned i=0;i<length;++i){const auto c=image[at+433+i];if(c<32||c=='/'||c=='\\')throw std::runtime_error("Unsafe ADF file name");name+=char(std::tolower(c));}
                    name=prefix+name;const auto type=int32_t(disk.word(at+508));
                    if(type==2)directory(entry,name+"/");
                    else if(type==-3){
                        const size_t size=disk.word(at+324);if(size>image.size())throw std::runtime_error("Invalid ADF file size");
                        Bytes bytes;bytes.reserve(size);
                        if(!ffs){
                            auto pointer=disk.word(at+16);uint32_t sequence=1;
                            while(pointer){
                                if(!used_data.insert(pointer).second)throw std::runtime_error("Cyclic or shared ADF data block");
                                const auto data=disk.block(pointer);disk.checksum(data);const size_t count=disk.word(data+12);
                                if(disk.word(data)!=8||disk.word(data+4)!=entry||disk.word(data+8)!=sequence++||count>488||count>size-bytes.size())throw std::runtime_error("Invalid OFS data chain");
                                bytes.insert(bytes.end(),image.begin()+data+24,image.begin()+data+24+count);pointer=disk.word(data+16);
                            }
                        }else{
                            uint32_t extension=entry;std::set<uint32_t> extensions;
                            while(extension){
                                if(!extensions.insert(extension).second)throw std::runtime_error("Cyclic FFS extension");
                                const auto ext=disk.block(extension);disk.checksum(ext);
                                if(extension!=entry && (disk.word(ext)!=16 || int32_t(disk.word(ext+508))!=-3))throw std::runtime_error("Invalid FFS extension");
                                const auto count=disk.word(ext+8);if(count>72)throw std::runtime_error("Invalid FFS block count");
                                for(uint32_t i=0;i<count;++i){auto pointer=disk.word(ext+308-i*4);if(!used_data.insert(pointer).second)throw std::runtime_error("Shared FFS data block");const auto data=disk.block(pointer);const auto n=std::min(size_t(512),size-bytes.size());if(!n)throw std::runtime_error("Excess FFS data");bytes.insert(bytes.end(),image.begin()+data,image.begin()+data+n);}
                                extension=disk.word(ext+504);
                            }
                        }
                        if(bytes.size()!=size || !parsed.emplace(name,std::move(bytes)).second)throw std::runtime_error("Incomplete or duplicate ADF file");
                    }else throw std::runtime_error("Unsupported ADF link or entry type");
                    entry=disk.word(at+496);
                }
            }
        };
        directory(root,"");files=std::move(parsed);error.clear();return true;
    }catch(const std::exception& exception){error=exception.what();return false;}
}
}
