#include "import/presentation_resources.hpp"
#include <algorithm>
#include <iostream>
#include <stdexcept>
using namespace pinkie::import;
void check(bool ok) {if(!ok)throw std::runtime_error("Presentation conversion check failed");}
int main() {
    Bytes planet(51200,0);planet[123]=77;
    fit_planet_bitmap(planet,GameLayout::Rnx);check(planet.size()==44800 && planet[123]==77);
    fit_planet_bitmap(planet,GameLayout::Original);check(planet.size()==44800);
    auto reject_planet=[&](Bytes bad,GameLayout layout) {
        const auto original=bad;bool rejected=false;
        try {fit_planet_bitmap(bad,layout);}catch(const std::exception&) {rejected=true;}
        check(rejected && bad==original);
    };
    reject_planet(Bytes(51200),GameLayout::Original);
    planet.assign(51200,0);planet.back()=1;reject_planet(planet,GameLayout::Rnx);
    reject_planet(Bytes(44801),GameLayout::Rnx);
    Bytes image(0x80600,0);image[0x8054a]='A';image[0x8054b]='B';
    for(size_t row=0;row<16;++row)for(size_t plane=0;plane<4;++plane) {
        image[0x7c0da+row*4+plane]=0x80>>plane;
        image[0x7c0da+64+row*4+plane]=0x10>>plane;
    }
    image[0x100]='A';image[0x101]=' ';image[0x102]='B';
    Bytes bitmap(44800,255);paint_original_text(image,bitmap,0x100,9,5);
    const size_t at=5*1600+9;
    for(size_t row=0;row<16;++row)for(size_t plane=0;plane<5;++plane) {
        check(bitmap[at+row*200+plane*40]==(plane<4?0x80>>plane:0));
        check(bitmap[at+1+row*200+plane*40]==255);
        check(bitmap[at+2+row*200+plane*40]==(plane<4?0x10>>plane:0));
    }
    auto retained=bitmap;image[0x102]='?';bool rejected=false;
    try {paint_original_text(image,bitmap,0x100,9,5);}catch(const std::runtime_error&) {rejected=true;}
    check(rejected && bitmap==retained);
    image[0x101]=255;image[0x102]='B';bitmap.assign(44800,0);
    paint_original_text(image,bitmap,0x100,9,5);check(bitmap[at+1600]==0x10);
    Bytes delta{0,2,0,3,0,2,7,8,0,1,0,1,9,255};
    bitmap.assign(44800,0);bitmap[39400]=42;apply_picture_delta(bitmap,delta);
    check(bitmap[3]==7 && bitmap[4]==8 && bitmap[6]==9);
    for(size_t row=1;row<=6;++row)check(bitmap[39400+row*200]==42);
    retained=bitmap;delta.pop_back();delta.pop_back();rejected=false;
    try {apply_picture_delta(bitmap,delta);}catch(const std::runtime_error&) {rejected=true;}
    check(rejected && bitmap==retained);
    for(int section=1;section<=5;++section) {
        std::array<uint8_t,240> identity{},graphics{};for(size_t i=0;i<240;++i)identity[i]=i;
        graphics=identity;const unsigned period=section==3?1:section==4?24:48;
        for(unsigned tick=1;tick<=period;++tick) {
            advance_world_graphics(graphics,section,tick);auto sorted=graphics;std::sort(sorted.begin(),sorted.end());check(sorted==identity);
        }
        check(graphics==identity);
    }
    std::cout<<"Text planes/newlines, transactional errors, picture deltas and graphic cycles passed\n";
}
