#pragma once
#include "assets.hpp"
#include <algorithm>
#include <bit>
#include <cstring>
#include <span>
namespace pinkie {
inline bool read_presentation_artwork(std::span<const uint8_t> bytes,
                                     std::array<SectionScreen,10>& output,std::string& error) {
    constexpr size_t cells=320*224,stride=96+cells;
    auto fail=[&](const char* message){error=std::string("presentation.bin: ")+message;return false;};
    auto word=[&](size_t at){return (unsigned(bytes[at])<<8)|bytes[at+1];};
    if(bytes.size()<8 || word(4)!=320 || word(6)!=224)return fail("invalid canvas");
    size_t cursor=8;unsigned mask=0;
    if(std::memcmp(bytes.data(),"PKP2",4)==0) {
        if(bytes.size()<10)return fail("missing presence mask");
        mask=word(8);cursor=10;
        if(!mask || (mask&~1023u))return fail("invalid presence mask");
    } else if(std::memcmp(bytes.data(),"PKPR",4)==0) {
        const size_t count=(bytes.size()-8)/stride;
        if(count!=4 && count!=6 && count!=10)return fail("invalid legacy screen count");
        mask=(1u<<count)-1;
    } else return fail("invalid signature");
    if(bytes.size()!=cursor+std::popcount(mask)*stride)return fail("invalid record length");
    std::array<SectionScreen,10> parsed{};
    for(size_t i=0;i<parsed.size();++i)if(mask&(1u<<i)) {
        auto& screen=parsed[i];
        for(size_t c=0;c<32;++c)screen.palette[c]={bytes[cursor+c*3],bytes[cursor+c*3+1],bytes[cursor+c*3+2]};
        screen.pens.assign(bytes.begin()+cursor+96,bytes.begin()+cursor+stride);
        if(std::any_of(screen.pens.begin(),screen.pens.end(),[](auto pen){return pen>=32;}))return fail("invalid pixel pen");
        cursor+=stride;
    }
    output=std::move(parsed);error.clear();return true;
}
}
