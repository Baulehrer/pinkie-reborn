#include "hud.hpp"
#include "original_data.hpp"
#include <algorithm>
namespace pinkie {
namespace {
constexpr OriginalBytes graphics{0x7b3ac,1864};
constexpr OriginalBytes background{0x260,5280};
constexpr unsigned air_template=0x200, digits=0x2c8, banner=0x548;
}
void Hud::icon(unsigned slot,unsigned stage) {
    for(unsigned row=0;row<64;++row) for(unsigned byte=0;byte<2;++byte)
        buffer[4+slot*2+row*40+byte]=graphics[stage*128+row*2+byte];
}
void Hud::reset() {
    std::copy_n(background+0x800-0x260,buffer.size(),buffer.begin());stages.fill(0);displayed_air=4;lives_dirty=true;displayed_score=0xffffffff;
    for(unsigned row=0;row<64;++row)for(unsigned byte=0;byte<7;++byte)
        buffer[32+row*40+byte]=graphics[banner+row*8+byte];
    for(unsigned slot=0;slot<5;++slot)icon(slot,0);
    for(unsigned row=0;row<20;++row)for(unsigned byte=0;byte<10;++byte)buffer[978+row*40+byte]=0;
}
void Hud::step(int& lives,uint32_t score,uint16_t air,uint32_t tick) {
    if(lives_dirty && lives>=0) {
        if(lives>=5)lives=4;
        unsigned slot=0;
        while(slot<=static_cast<unsigned>(lives) && stages[slot]==4)++slot;
        if(slot>static_cast<unsigned>(lives))lives_dirty=false;
        else if((tick&3)==0) {icon(slot,stages[slot]);++stages[slot];}
    }
    if(displayed_air!=air) {
        const unsigned column=displayed_air/6;
        if(static_cast<int8_t>(column&255)>80)displayed_air=480;
        else {
            const unsigned byte=column/8,mask=1u<<(7-column%8);
            if(static_cast<int16_t>(displayed_air)>static_cast<int16_t>(air)) {
                displayed_air-=6;
                for(unsigned row=0;row<20;++row)buffer[978+byte+row*40]|=mask;
            } else {
                if(static_cast<int16_t>(displayed_air)>6)
                    for(unsigned row=0;row<20;++row) {
                        auto& dest=buffer[978+byte+row*40];
                        dest=static_cast<uint8_t>((dest&~mask)|(graphics[air_template+byte+row*10]&mask));
                    }
                displayed_air+=6;
            }
        }
    }
    if(displayed_score!=score) {
        displayed_score=score;
        for(int digit=6;digit>=0;--digit) {
            const unsigned n=score%10;score/=10;
            for(unsigned row=0;row<64;++row)
                buffer[32+digit+row*40]=graphics[digits+(n/2)*128+(n&1)+row*2];
        }
    }
}
void draw_hud(Renderer& renderer,const Hud& hud,int offset) {
    for(unsigned y=0;y<33;++y)for(unsigned x=0;x<320;++x) {
        const uint8_t* row=y>=9 && y<25?hud.buffer.data()+(y-9)*160:background+y*160;
        uint8_t pen=0;
        for(unsigned plane=0;plane<4;++plane)pen|=((row[plane*40+x/8]>>(7-x%8))&1)<<plane;
        if(static_cast<int>(x)+kHudX>=0)renderer.put_pixel(static_cast<int>(x)+kHudX+offset,y+kHudPaletteY,pen);
    }
}
} // namespace pinkie
