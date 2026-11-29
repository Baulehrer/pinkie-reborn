#include "game_hunks.hpp"
#include "rnc.hpp"
#include <algorithm>
#include <stdexcept>
namespace pinkie::import {
namespace {
uint32_t word(std::span<const uint8_t> bytes,size_t offset) {
    if(offset>bytes.size() || bytes.size()-offset<4)throw std::runtime_error("Truncated game hunk");
    return (uint32_t(bytes[offset])<<24)|(uint32_t(bytes[offset+1])<<16)|
           (uint32_t(bytes[offset+2])<<8)|bytes[offset+3];
}
void store(Bytes& bytes,size_t offset,uint32_t value) {
    for(int i=3;i>=0;--i) {bytes[offset+i]=value;value>>=8;}
}
GameHunk split(std::span<const uint8_t> bytes,size_t code_size) {
    if(word(bytes,code_size)!=0x3ec)throw std::runtime_error("Missing game relocation table");
    GameHunk hunk;size_t cursor=code_size+4;
    while(true) {
        auto count=word(bytes,cursor);cursor+=4;
        if(!count)break;
        auto target=word(bytes,cursor);cursor+=4;
        if(target>3 || count>(bytes.size()-cursor)/4)throw std::runtime_error("Invalid game relocation group");
        for(uint32_t i=0;i<count;++i) {
            auto offset=word(bytes,cursor);cursor+=4;
            if((offset&1) || offset>code_size || code_size-offset<4)
                throw std::runtime_error("Invalid game relocation offset");
            hunk.relocations.push_back({offset,target});
        }
    }
    if(cursor!=bytes.size())throw std::runtime_error("Trailing game relocation data");
    hunk.code.assign(bytes.begin(),bytes.begin()+code_size);return hunk;
}
}
bool read_game_hunks(std::span<const uint8_t> program, GameHunks& output, std::string& error) {
    try {
        if(word(program,0)!=0x3f3 || word(program,4)!=0 || word(program,12)!=0)
            throw std::runtime_error("Unsupported game executable header");
        const auto count=word(program,8);
        if((count!=5 && count!=7) || word(program,16)!=count-1)
            throw std::runtime_error("Unsupported game executable hunk count");
        std::array<size_t,4> allocated{};
        for(size_t i=0;i<4;++i)allocated[i]=size_t(word(program,20+(count-4+i)*4)&0x3fffffff)*4;
        GameHunks parsed;
        size_t first_code=0,second_code=0;
        if(allocated[1]==285808 && allocated[3]==157024) {
            parsed.layout=GameLayout::Original;first_code=135880;second_code=267568;
        } else if(allocated[1]==243408 && allocated[3]==35024) {
            parsed.layout=GameLayout::Rnx;first_code=138120;second_code=245260;
        } else throw std::runtime_error("Unsupported Pinkie program layout");
        parsed.hunks[1].bss_size=allocated[1];parsed.hunks[3].bss_size=allocated[3];
        size_t found=0;
        for(size_t offset=20+count*4;offset+18<=program.size();++offset) {
            if(program[offset]!='R'||program[offset+1]!='N'||program[offset+2]!='C'||program[offset+3]!=1)continue;
            Bytes decoded;size_t consumed=0;std::string why;
            // Loader code also contains the literal RNC magic for its decoder.
            // Only complete checksum-valid frames are actual hunk candidates.
            if(!unpack_rnc(program.subspan(offset),decoded,consumed,why))continue;
            if(found>=2)throw std::runtime_error("Unexpected extra compressed game hunk");
            const size_t index=found==0?0:2;
            parsed.hunks[index]=split(decoded,found==0?first_code:second_code);
            if(parsed.hunks[index].size()>allocated[index])throw std::runtime_error("Game hunk exceeds allocation");
            ++found;offset+=consumed-1;
        }
        if(found!=2)throw std::runtime_error("Missing compressed game hunks");
        output=std::move(parsed);error.clear();return true;
    } catch(const std::exception& e) {error=e.what();return false;}
}
Bytes link_game_hunks(const GameHunks& game) {
    std::array<size_t,4> bases{};size_t total=0;
    for(size_t i=0;i<4;++i) {
        if(game.hunks[i].size()>4*1024*1024 || total>4*1024*1024-game.hunks[i].size())
            throw std::runtime_error("Game image too large");
        bases[i]=total;total+=game.hunks[i].size();
    }
    if(total>4*1024*1024)throw std::runtime_error("Game image too large");
    Bytes image(total,0);
    for(size_t i=0;i<4;++i) {
        const auto& hunk=game.hunks[i];
        std::copy(hunk.code.begin(),hunk.code.end(),image.begin()+bases[i]);
        for(auto relocation : hunk.relocations) {
            if(relocation.target>=4)throw std::runtime_error("Invalid relocation target");
            const auto value=word(hunk.code,relocation.offset);
            // The original executable contains absolute hardware/ROM references
            // in relocation groups too. These are deliberately left absolute.
            if(value<game.hunks[relocation.target].size())
                store(image,bases[i]+relocation.offset,value+bases[relocation.target]);
        }
    }
    return image;
}
}
