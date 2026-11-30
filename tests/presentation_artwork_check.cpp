#include "presentation_artwork.hpp"
#include <iostream>
#include <stdexcept>
using namespace pinkie;
using Bytes=std::vector<uint8_t>;
void check(bool value) {if(!value)throw std::runtime_error("Presentation artwork check failed");}
Bytes packed(unsigned mask,bool legacy=false) {
    constexpr size_t stride=96+320*224;
    const size_t header_size=legacy?8:10;
    Bytes bytes(header_size+std::popcount(mask)*stride,0);
    const std::array<uint8_t,8> header{'P','K','P',uint8_t(legacy?'R':'2'),1,64,0,224};
    std::copy(header.begin(),header.end(),bytes.begin());
    if(!legacy){bytes[8]=mask>>8;bytes[9]=mask;}
    size_t cursor=header_size;
    for(unsigned i=0;i<10;++i)if(mask&(1u<<i)) {
        const size_t at=cursor;std::fill_n(bytes.begin()+at,stride,uint8_t(i+1));cursor+=stride;
        bytes[at]=uint8_t(20+i);bytes[at+1]=30;bytes[at+2]=40;
    }
    return bytes;
}
int main() {
    std::array<SectionScreen,10> screens;std::string error;
    for(unsigned count:{4,6,10}) {
        const auto bytes=packed((1u<<count)-1,true);
        check(read_presentation_artwork(bytes,screens,error));
        for(unsigned i=0;i<10;++i)check(screens[i].pens.empty()==(i>=count));
    }
    const auto bytes=packed((1u<<1)|(1u<<3)|(1u<<5));
    check(read_presentation_artwork(bytes,screens,error));
    check(screens[0].pens.empty() && screens[2].pens.empty() && screens[4].pens.empty());
    check(screens[1].pens.size()==320*224 && screens[1].pens.front()==2 && screens[5].pens.front()==6);
    check(screens[3].palette[0].r==23 && screens[3].palette[0].g==30);
    auto reject=[&](const Bytes& bad) {
        screens[9].pens={7};
        check(!read_presentation_artwork(bad,screens,error) && !error.empty() && screens[9].pens==Bytes{7});
    };
    reject({});auto bad=bytes;bad[0]='!';reject(bad);
    bad=bytes;bad[4]=0;reject(bad);bad=bytes;bad.resize(9);reject(bad);
    bad=bytes;bad[8]=bad[9]=0;reject(bad);bad=bytes;bad[8]=4;reject(bad);
    bad=bytes;bad.pop_back();reject(bad);bad=bytes;bad.push_back(0);reject(bad);
    bad=bytes;bad[10+96]=32;reject(bad);
    reject(packed(3,true));
    std::cout<<"Legacy cards, optional intro/reaction slots, malformed masks and transactional failures passed\n";
}
