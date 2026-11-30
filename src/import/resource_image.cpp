#include "resource_image.hpp"
#include <algorithm>
#include <array>
#include <stdexcept>
namespace pinkie::import {
namespace {
struct ResourceRange {uint32_t canonical,source,size;};
struct AddressPair {uint32_t canonical,source;};
struct FramePair {uint32_t canonical,source,crop;};
#include "rnx_profile.inc"
constexpr uint32_t pool=original_image_size;
void require(bool condition,const char* error) {if(!condition)throw std::runtime_error(error);}
uint32_t read(const Bytes& bytes,size_t at,size_t count=4) {
    require(at<=bytes.size() && count<=bytes.size()-at,"RNX resource outside source image");
    uint32_t value=0;for(size_t i=0;i<count;++i)value=(value<<8)|bytes[at+i];return value;
}
void write(Bytes& bytes,size_t at,uint32_t value,size_t count=4) {
    require(at<=bytes.size() && count<=bytes.size()-at,"RNX resource outside destination image");
    for(size_t i=count;i>0;--i){bytes[at+i-1]=value;value>>=8;}
}
uint64_t fingerprint(const GameHunk& hunk) {
    uint64_t hash=14695981039346656037ull;
    auto byte=[&](uint8_t value){hash=(hash^value)*1099511628211ull;};
    for(auto value:hunk.code)byte(value);
    for(auto relocation:hunk.relocations)for(auto value:{relocation.offset,relocation.target})
        for(int shift=24;shift>=0;shift-=8)byte(value>>shift);
    return hash;
}
void copy(Bytes& output,size_t destination,const Bytes& input,size_t source,size_t count) {
    require(source<=input.size() && count<=input.size()-source &&
            destination<=output.size() && count<=output.size()-destination,"Invalid RNX resource span");
    std::copy_n(input.begin()+source,count,output.begin()+destination);
}
void sound(Bytes& image,const Bytes& source) {
    // RNX has 61 effects, a mute entry, 22 instruments and 21 loaded samples.
    // Materialize the native ABI explicitly: zeroed relocation spans alone
    // cannot distinguish the shorter tables from their adjacent data.
    std::fill(image.begin()+0x871dc,image.begin()+0x90166,0);
    constexpr size_t script_begin=0x7c73e,script_end=0x7d2d4;
    auto script_address=[&](uint32_t address) {
        require(address>=script_begin && address<script_end,"Invalid RNX sound script address");
        return uint32_t(0x873e0+address-script_begin);
    };
    constexpr std::array<unsigned,11> sizes{8,4,1,4,6,4,4,4,8,4,8};
    for(size_t event=0;event<61;++event) {
        auto pc=read(source,0x7c572+event*6);
        write(image,0x871dc+event*6,script_address(pc));
        write(image,0x871dc+event*6+4,read(source,0x7c572+event*6+4,2),2);
        bool stopped=false;
        for(size_t step=0;step<1000;++step) {
            require(pc>=script_begin && pc<script_end,"Truncated RNX sound script");
            const auto op=read(source,pc,1);
            require(op<sizes.size() && sizes[op]<=script_end-pc,"Invalid RNX sound instruction");
            if(op==0)require(read(source,pc+2,2)<22,"Invalid RNX sound instrument");
            if(op==2){stopped=true;break;}
            pc+=sizes[op];
        }
        require(stopped,"Unterminated RNX sound script");
    }
    require(read(source,0x7c572+61*6)==0 && read(source,0x7c572+61*6+4,2)==0x4000,"Invalid RNX mute entry");
    write(image,0x871dc+67*6+4,0x4000,2);
    copy(image,0x873e0,source,script_begin,script_end-script_begin);
    for(size_t i=0;i<22;++i) {
        const auto address=read(source,0x7c6e6+i*4);
        require(address>=0x7d3f8 && address<0x7d500 && (address-0x7d3f8)%12==0,"Invalid RNX instrument descriptor");
        write(image,0x87374+i*4,0x8819a+address-0x7d3f8);
    }
    copy(image,0x8819a,source,0x7d3f8,22*12);
    for(size_t i=0;i<28;++i) {
        uint32_t address=0x8bcb8;
        if(i<=21) {
            const auto raw=read(source,0x7d39c+i*4);
            require(raw>=0x7d53e && raw<=0x80ed4,"Invalid RNX sample endpoint");
            address=rnx_sample_address(raw);
        } else if(i==26)address=0x90152;
        else if(i==27)address=0x90166;
        write(image,0x8812a+i*4,address);
    }
    for(size_t i=0;i<10;++i)write(image,0x882de + i*4,0x88306);
    copy(image,0x88306,source,0x7d528,22);
    copy(image,0x88322,source,0x7d53e,0x80ed4 - 0x7d53e + 2);
    copy(image,0x90152,source,0x80ed4,20);
}
void font(Bytes& image,const Bytes& source) {
    std::vector<uint8_t> characters;
    for(size_t i=0;i<42;++i) {
        const auto character=read(source,0x75556+i,1);
        // This alphabet contains a duplicate zero and ends immediately before code.
        if(std::find(characters.begin(),characters.end(),character)!=characters.end())continue;
        copy(image,0x7c0da+characters.size()*64,source,0x71960+i*64,64);
        characters.push_back(character);
    }
    // Native UI symbols absent from this revision's font, drawn as simple 5x7
    // strokes. These are port artwork, not embedded original game graphics.
    struct Symbol {uint8_t character;std::array<uint8_t,7> rows;};
    constexpr Symbol symbols[]={
        {'-',{0,0,0,31,0,0,0}}, {'+',{0,4,4,31,4,4,0}},
        {'=',{0,0,31,0,31,0,0}}, {'&',{12,18,20,8,21,18,13}},
        {'%',{25,25,2,4,8,19,19}}, {'^',{4,10,17,0,0,0,0}},
        {163,{6,9,8,28,8,8,31}}, {'$',{4,15,20,14,5,30,4}}};
    for(const auto& symbol:symbols) {
        const size_t destination=0x7c0da+characters.size()*64;
        std::fill_n(image.begin()+destination,64,0);
        for(size_t row=0;row<7;++row)for(size_t repeat=0;repeat<2;++repeat)for(size_t plane=0;plane<4;++plane)
            image[destination+(1+row*2+repeat)*4+plane]=symbol.rows[row]<<2;
        characters.push_back(symbol.character);
    }
    require(characters.size()==49,"Invalid RNX font alphabet");
    std::copy(characters.begin(),characters.end(),image.begin()+0x8054a);image[0x8054a+characters.size()]=0;
    // This revision does not contain the later-layout password table. Progress masks
    // receive stable, typable codes without borrowing another edition's data.
    for(size_t i=0;i<30;++i) {
        const size_t destination=0x7f738+i*10;
        const std::array<uint8_t,10> code{'P','I','N','K','I','E',uint8_t('A'+i/26),uint8_t('A'+i%26),0,0};
        std::copy(code.begin(),code.end(),image.begin()+destination);
    }
}
void frames(Bytes& image,const Bytes& source) {
    for(const auto& frame:rnx_frames) {
        const size_t destination=frame.canonical;
        if(!frame.source) {
            // Separate eye overlays do not exist in RNX. Leave them transparent.
            write(image,destination,pool+138120);write(image,destination+4,pool+138120);
            write(image,destination+8,514,2);write(image,destination+10,0xf6,2);
            write(image,destination+12,8);write(image,destination+16,10,2);
            write(image,destination+18,frame.canonical==0x6ecdc?6:9,2);write(image,destination+20,1,2);continue;
        }
        copy(image,destination,source,frame.source,22);
        const auto source_gfx=read(source,frame.source),source_mask=read(source,frame.source+4);
        const auto stride=read(source,frame.source+16,2),height=read(source,frame.source+12);
        require((stride==10 || stride==20 || stride==30) && height>frame.crop && height<=64,"Invalid RNX sprite descriptor");
        const auto gfx=(source_gfx<138120?pool+source_gfx:source_gfx-2240)+frame.crop*stride;
        auto mask=source_mask<138120?pool+source_mask:source_mask-2240;
        if(source_gfx>=138120) {
            require(gfx%5==0,"Invalid RNX sprite sheet offset");
            // Masks are generated from the loaded sheet by the native converter.
            mask=0x40000+gfx/5;
        }
        require(gfx<=image.size() && (height-frame.crop)*stride<=image.size()-gfx,"Truncated RNX sprite pixels");
        write(image,destination,gfx);write(image,destination+4,mask);
        write(image,destination+10,stride==10?0xf6:stride==20?0xf4:0xf2,2);
        if(frame.crop) {
            write(image,destination+8,(height-frame.crop)*64+stride/10+1,2);
            write(image,destination+12,height-frame.crop);
            write(image,destination+20,uint16_t(read(source,frame.source+20,2)+frame.crop),2);
        }
    }
}
}
uint32_t rnx_resource_address(uint32_t address) {
    if(!address)return 0;
    if(address>=138120 && address<381528)return address-2240;
    if(address>=626788 && address<661812)return address+62468;
    if(address<138120)return pool+address;
    switch(address) {
    case 0x5d25a:return 0x67c94;
    case 0x71960:return 0x7c0da;
    case 0x75556:return 0x8054a;
    case 0x723de:return 0x7cd60;
    case 0x7d39c:return 0x8812a;
    case 0x7d528:return 0x88306;
    case 0x8a12e:return 0x99534;
    }
    const auto exact=std::lower_bound(std::begin(rnx_addresses),std::end(rnx_addresses),address,
        [](const auto& pair,uint32_t value){return pair.source<value;});
    if(exact!=std::end(rnx_addresses) && exact->source==address)return exact->canonical;
    for(const auto& range:rnx_ranges)if(address>=range.source && address-range.source<range.size)
        return range.canonical+address-range.source;
    return address; // Absolute chipset/ROM references remain absolute.
}
uint32_t rnx_animation_word(uint32_t value) {
    if((value>>16)==0xfffd)return 0xfed40000|(value&65535);
    if((value>>16)==0xfffe)return 0xff380000|(value&65535);
    if(value>=381528 && value<626788)return rnx_resource_address(value);
    return value;
}
uint32_t rnx_sample_address(uint32_t address) {
    // PCM spans are authoritative here. Repeated pointers in the shorter RNX
    // table have different indices from the later revision's relocation table.
    if(address>=0x7d53e && address<=0x80ed4)return 0x88322+address-0x7d53e;
    return rnx_resource_address(address);
}
Bytes make_resource_image(const GameHunks& game) {
    if(game.layout==GameLayout::Original)return link_game_hunks(game);
    require(game.hunks[1].size()==243408 && game.hunks[3].size()==35024 &&
            fingerprint(game.hunks[0])==0x0a895c0f645fb019ull &&
            fingerprint(game.hunks[2])==0xa9ef2e781af91e68ull,"Unknown RNX revision; resource conversion refused");
    const auto source=link_game_hunks(game);require(source.size()==661812,"Invalid RNX image size");
    Bytes image(pool+138120+80,0);
    for(const auto& range:rnx_ranges)copy(image,range.canonical,source,range.source,range.size);
    copy(image,0,source,0,0x1700);copy(image,pool,source,0,138120);
    for(size_t h:{size_t(0),size_t(2)})for(const auto& relocation:game.hunks[h].relocations) {
        const size_t at=(h==2?381528:0)+relocation.offset;
        for(const auto& range:rnx_ranges)if(at>=range.source && at-range.source<=range.size && range.size-(at-range.source)>=4) {
            write(image,range.canonical+at-range.source,rnx_resource_address(read(source,at)));break;
        }
    }
    font(image,source);
    sound(image,source);
    for(size_t offset=0;offset<568;offset+=4)write(image,0x6beaa+offset,rnx_animation_word(read(source,0x612b4+offset)));
    for(size_t offset=0;offset<44;offset+=4)write(image,0x7cd60+offset,rnx_resource_address(read(source,0x723de + offset)));
    frames(image,source);return image;
}
}
