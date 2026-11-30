#include "presentation_resources.hpp"
#include "rnc.hpp"
#include "map_graph.hpp"
#include <algorithm>
#include <initializer_list>
#include <stdexcept>
namespace pinkie::import {
namespace {
void check(bool ok,const char* message) {if(!ok)throw std::runtime_error(message);}
std::span<const uint8_t> slice(std::span<const uint8_t> bytes,size_t at,size_t size) {
    check(at<=bytes.size() && size<=bytes.size()-at,"Presentation source range exceeds resource");return bytes.subspan(at,size);
}
uint32_t word(std::span<const uint8_t> bytes,size_t at,int size=4) {
    uint32_t value=0;for(auto byte:slice(bytes,at,size))value=(value<<8)|byte;return value;
}
void append(Bytes& out,std::span<const uint8_t> bytes) {out.insert(out.end(),bytes.begin(),bytes.end());}
void number(Bytes& out,uint32_t value,int size=2) {for(int shift=(size-1)*8;shift>=0;shift-=8)out.push_back(value>>shift);}
Bytes header(const char* magic) {Bytes out(magic,magic+4);number(out,320);number(out,224);return out;}
Bytes palette(std::span<const uint8_t> image,size_t address,size_t count=32) {
    Bytes out;for(size_t i=0;i<count;++i) {auto rgb=word(image,address+i*2,2);for(int shift:{8,4,0})out.push_back(((rgb>>shift)&15)*17);}return out;
}
Bytes pixels(std::span<const uint8_t> planar) {
    check(planar.size()==44800,"Invalid presentation bitmap size");Bytes out(320*224,0);
    for(size_t y=0;y<224;++y)for(size_t x=0;x<320;++x)for(size_t p=0;p<5;++p)
        out[y*320+x]|=((planar[y*200+p*40+x/8]>>(7-x%8))&1)<<p;
    return out;
}
Bytes resource(const DiskSet& source,const std::string& name) {
    auto raw=find_shared_resource(source,name);
    if(!raw && name=="select.mod")raw=find_shared_resource(source,"intro.mod");
    if(!raw && name=="select.mod")raw=find_shared_resource(source,"world1.mod");
    if(!raw)throw std::runtime_error("Missing presentation resource: "+name);
    Bytes decoded;std::string error;if(!decode_resource(*raw,decoded,error))throw std::runtime_error(name+": "+error);
    if(name=="plntscn")fit_planet_bitmap(decoded,source.game.layout);
    return decoded;
}
Bytes embedded(std::span<const uint8_t> image,size_t address) {
    Bytes out;size_t consumed=0;std::string error;
    if(!unpack_rnc(slice(image,address,image.size()-std::min(address,image.size())),out,consumed,error))throw std::runtime_error(error);
    return out;
}
void screen(Bytes& out,std::span<const uint8_t> image,size_t colors,std::span<const uint8_t> bitmap) {
    append(out,palette(image,colors));append(out,pixels(bitmap));
}
Bytes map_permutation(std::span<const uint8_t> image,size_t handler) {
    // Recognize only the original declarative byte-rotation chains. Build their
    // permutation directly; this is not a CPU interpreter or an executable call.
    check(word(image,handler,2)==0x3039 && word(image,handler+2)==0x67c94 &&
          word(image,handler+6,2)==0x0240 && word(image,handler+8,2)==3 &&
          word(image,handler+10,2)==0x6600,"Unsupported map animation header");
    auto index=[&](uint32_t address) {check(address>=0xa8558 && address<0xa8648,"Map animation address outside graphic table");return size_t(address-0xa8558);};
    Bytes result(240);for(size_t i=0;i<240;++i)result[i]=i;
    size_t cursor=handler+14;
    for(size_t group=0;group<64;++group) {
        if(word(image,cursor,2)==0x4e75) {
            const auto target=handler+12+int16_t(word(image,handler+12,2));
            check(target==cursor,"Map animation branch target mismatch");return result;
        }
        check(word(image,cursor,2)==0x1039,"Unsupported map animation rotation");
        auto previous=index(word(image,cursor+2));const auto first=result[previous];cursor+=6;
        size_t moves=0;
        while(word(image,cursor,2)==0x13f9 && ++moves<=240) {
            auto source=index(word(image,cursor+2)),destination=index(word(image,cursor+6));
            check(destination==previous,"Invalid map animation rotation chain");
            result[destination]=result[source];previous=source;cursor+=10;
        }
        check(moves>0 && moves<=240 && word(image,cursor,2)==0x13c0 && index(word(image,cursor+2))==previous,"Invalid map animation rotation end");
        result[previous]=first;cursor+=6;
    }
    throw std::runtime_error("Map animation exceeds rotation limit");
}
Bytes map_art(const DiskSet& source,std::span<const uint8_t> image) {
    Bytes out{'P','K','L','M'};number(out,1);number(out,5);append(out,palette(image,0x22e,16));
    const std::array<size_t,5> maps{0x8413e,0x846aa,0x84b8c,0x8505e,0x854e0};
    const std::array<size_t,5> animations{0x80b08,0x80cfa,0x80f04,0x810d0,0x81122};
    const std::array<std::pair<int,int>,5> origins{{{320,128},{336,288},{192,176},{112,432},{528,80}}};
    for(size_t section=0;section<5;++section) {
        const auto width=word(image,maps[section],1),height=word(image,maps[section]+1,1);
        check(width>0 && width<=120 && height>0 && height<=200,"Invalid map artwork dimensions");
        auto ids=slice(image,maps[section]+2,width*height);check(std::all_of(ids.begin(),ids.end(),[](auto tile){return tile<240;}),"Invalid map artwork tile");
        const auto [origin_x,origin_y]=origins[section];
        number(out,width);number(out,height);number(out,origin_x);number(out,origin_y);append(out,palette(image,0x83fb8+section*64));
        const auto atlas=resource(source,"l"+std::to_string(section+1)+"select");check(atlas.size()==38400,"Invalid map atlas");
        // The map atlas has the same planar row layout as full screens.
        auto extended=atlas;extended.resize(44800,0);auto decoded=pixels(extended);append(out,slice(decoded,0,320*192));append(out,ids);
        append(out,map_permutation(image,animations[section]));
        for(size_t node=0;node<12;++node) {
            const auto& coordinate=pinkie::map_nodes[section*12+node];
            const int x=origin_x+coordinate.x,y=origin_y+coordinate.y;
            const int anchor=((y+8)/16)*120+(x+8)/16-4;
            for(size_t direction=0;direction<4;++direction) {
                size_t pointer=word(image,0x82d8a+section*192+node*16+direction*4);
                std::vector<Bytes> steps;int destination=anchor;bool terminal=false;
                if(pointer)for(size_t step=0;step<1024;++step) {
                    Bytes writes;size_t count=0;
                    for(size_t run=0;run<24000;++run) {
                        const auto tile=word(image,pointer,1);destination+=int8_t(word(image,pointer+1,1));
                        check(destination>=0 && destination/120<int(height) && destination%120<int(width) && tile<240,"Map reveal write outside artwork");
                        terminal=word(image,pointer+2,1)==255;
                        number(writes,(destination/120)*width+destination%120);writes.push_back(tile);writes.push_back(!terminal);++count;
                        if(terminal)break;
                        pointer+=2;
                        if(word(image,pointer,1)==0) {++pointer;break;}
                        check(run+1<24000,"Map reveal step exceeds limit");
                    }
                    Bytes encoded;number(encoded,count);append(encoded,writes);steps.push_back(std::move(encoded));
                    if(terminal)break;
                }
                check(!pointer || terminal,"Unterminated map reveal stream");
                number(out,steps.size());for(const auto& step:steps)append(out,step);
            }
        }
    }
    return out;
}

}
void paint_original_text(std::span<const uint8_t> image,Bytes& planar,size_t text,unsigned x,unsigned y) {
    check(planar.size()==44800 && x<40 && y<28,"Invalid text destination");
    size_t alphabet_size=0;
    while(alphabet_size<64 && word(image,0x8054a+alphabet_size,1))++alphabet_size;
    check(alphabet_size>0 && alphabet_size<64,"Invalid original font alphabet");
    Bytes painted=planar;
    size_t line=y*1600+x,destination=line;
    for(size_t count=0;count<4096;++count) {
        const auto character=word(image,text+count,1);if(!character) {planar=std::move(painted);return;}
        if(character==255) {line+=1600;destination=line;continue;}
        if(character!=32) {
            size_t index=0;while(index<alphabet_size && word(image,0x8054a+index,1)!=character)++index;
            check(index<alphabet_size,"Character missing from original font");
            for(size_t row=0;row<16;++row)for(size_t plane=0;plane<5;++plane) {
                const auto at=destination+row*200+plane*40;
                check(at<planar.size(),"Text exceeds bitmap");
                painted[at]=plane==4?0:word(image,0x7c0da+index*64+row*4+plane,1);
            }
        }
        ++destination;
    }
    throw std::runtime_error("Unterminated presentation text");
}
void apply_picture_delta(Bytes& planar,std::span<const uint8_t> delta) {
    check(planar.size()==44800,"Invalid delta destination size");
    size_t cursor=2,destination=0;const auto count=word(delta,0,2);check(count>0,"Empty picture delta");
    // Validate before writing, preserving the original picture on malformed input.
    struct Patch {size_t destination,source,size;};std::vector<Patch> patches;
    for(size_t i=0;i<count;++i) {
        const auto skip=word(delta,cursor,2),length=word(delta,cursor+2,2);cursor+=4;
        check(length>0 && skip<=planar.size()-destination,"Invalid delta skip");destination+=skip;
        check(length<=planar.size()-destination,"Delta exceeds bitmap");slice(delta,cursor,length);
        patches.push_back({destination,cursor,length});cursor+=length;destination+=length;
    }
    // The original archive records carry one unused trailer byte.
    check(cursor==delta.size() || delta.size()-cursor==1,"Trailing picture delta data");
    for(auto patch:patches)std::copy_n(delta.begin()+patch.source,patch.size,planar.begin()+patch.destination);
    // Original 0x80492 repeats the final 200-byte line six times.
    const size_t last=0x2aea4-0x214bc;
    for(size_t row=1;row<=6;++row)std::copy_n(planar.begin()+last,200,planar.begin()+last+row*200);
}
void advance_world_graphics(std::array<uint8_t,240>& graphics,int section,unsigned tick) {
    check(section>=1 && section<=5,"Invalid graphics section");
    auto rotate=[&](std::initializer_list<size_t> addresses,size_t unit=1) {
        Bytes first;const auto start=*addresses.begin()-0xa8558;
        check(start+unit<=240,"Invalid graphics rotation");first.assign(graphics.begin()+start,graphics.begin()+start+unit);
        auto previous=start;
        for(auto it=addresses.begin()+1;it!=addresses.end();++it) {
            const auto next=*it-0xa8558;check(next+unit<=240,"Invalid graphics rotation");
            std::copy_n(graphics.begin()+next,unit,graphics.begin()+previous);previous=next;
        }
        std::copy(first.begin(),first.end(),graphics.begin()+previous);
    };
    auto common=[&] {
        if(tick&1) {rotate({0xa8637,0xa8638,0xa8639,0xa863a});rotate({0xa863b,0xa863c,0xa863d,0xa863e});}
        for(size_t base:{0xa85e4,0xa85f8,0xa860c,0xa8620})rotate({base,base+1,base+2});
        if(!(tick&3))for(size_t base:{0xa860f,0xa8623})rotate({base,base+1,base+2});
    };
    if(section==1 || section==5) {
        common();if(!(tick&3))for(size_t base:{0xa8643,0xa863f})rotate({base,base+1,base+2,base+3});
    } else if(section==2) {
        if(!(tick&3)) {
            for(size_t base:{0xa85bc,0xa85d0})rotate({base,base+1,base+2,base+3});
            for(size_t base:{0xa85fc,0xa8610,0xa8624,0xa8638})rotate({base,base+4,base+8},4);
        }
        if(tick&1) {rotate({0xa8608,0xa860a,0xa8630},2);rotate({0xa861c,0xa861e,0xa8644},2);}
        for(size_t base:{0xa85ac,0xa85e8})rotate({base,base+2,base+4},2);
        for(size_t base:{0xa85c0,0xa85d4})rotate({base,base+4,base+8},4);
    } else if(section==4) {
        if(!(tick&3)) {
            for(size_t base:{0xa861a,0xa862e})rotate({base,base+2},2);
            for(size_t base:{0xa8564,0xa8578,0xa858c,0xa85a0})rotate({base,base+4},4);
            for(size_t base:{0xa85b3,0xa85c7,0xa85db})for(size_t byte=0;byte<3;++byte)rotate({base+byte,base+byte+3,base+byte+6});
            for(size_t base:{0xa85f2,0xa8606})rotate({base,base+2,base+4},2);
            rotate({0xa85ef,0xa85f0,0xa85f1});
        }
        if(tick&1)rotate({0xa8628,0xa8629,0xa862a,0xa862b,0xa862c,0xa862d});
        common();
    }
}
void fit_planet_bitmap(Bytes& bitmap,GameLayout layout) {
    if(layout==GameLayout::Rnx && bitmap.size()==51200) {
        check(std::all_of(bitmap.begin()+44800,bitmap.end(),[](auto value){return value==0;}),"Unsupported RNX planet screen tail");
        bitmap.resize(44800); // The additional 32 rows contain no artwork.
    }
    check(bitmap.size()==44800,"Invalid planet bitmap");
}
void add_presentation_resources(const DiskSet& source,const Bytes& image,Files& output) {
    auto title=resource(source,"title");check(title.size()==44800,"Invalid original title bitmap");
    size_t font_size=0;while(font_size<64 && word(image,0x8054a+font_size,1))++font_size;
    check(font_size>0 && font_size<64,"Invalid font alphabet");
    auto title_pack=header("PKTM");number(title_pack,font_size);append(title_pack,palette(image,0x7ce54));append(title_pack,palette(image,0x7cf14));
    for(size_t choice=0;choice<4;++choice) {
        auto bitmap=title;const size_t at=0x2a3e2-0x214bc+choice*0x898;
        for(size_t row=0;row<15;++row) {check(at+row*40<bitmap.size(),"Invalid title marker");bitmap[at+row*40]|=0xe0;}
        append(title_pack,pixels(bitmap));
    }
    for(size_t index=0;index<font_size;++index) {
        title_pack.push_back(word(image,0x8054a+index,1));
        for(size_t y=0;y<16;++y)for(size_t x=0;x<8;++x) {
            uint8_t pen=0;for(size_t plane=0;plane<4;++plane)pen|=((word(image,0x7c0da+index*64+y*4+plane,1)>>(7-x))&1)<<plane;
            title_pack.push_back(pen);
        }
    }
    for(size_t i=0;i<30;++i)append(title_pack,slice(image,0x7f738+i*10,8));
    size_t demo=250;while(demo && word(image,0x6d470+(demo-1)*4)==0)--demo;
    number(title_pack,demo);append(title_pack,slice(image,0x6d470,demo*4));output["s1/title.bin"]=std::move(title_pack);
    auto ending=header("PKEM");
    const std::array<std::pair<size_t,unsigned>,4> messages{{{0x7fe3c,5},{0x7fe7b,4},{0x7fec9,7},{0x7fef0,8}}};
    for(auto [text,y]:messages) {Bytes bitmap(44800,0);paint_original_text(image,bitmap,text,9,y);screen(ending,image,0x7cf14,bitmap);}
    output["ending/messages.bin"]=std::move(ending);
    const auto planets=resource(source,"plntscn");check(planets.size()==44800,"Invalid planet bitmap");auto sections=header("PKSC");
    for(size_t section=0;section<5;++section) {
        auto bitmap=planets;const auto overlay=embedded(image,word(image,0x7cf5e + section*4));
        check(overlay.size()==128*48,"Invalid planet overlay");
        for(size_t y=0;y<128;++y)for(size_t x=0;x<12;++x) {
            uint8_t mask=0;for(size_t plane=0;plane<4;++plane) {const auto value=overlay[y*48+plane*12+x];mask|=value;bitmap[0x23414-0x214bc+y*200+plane*40+x]=value;}
            bitmap[0x23414-0x214bc+y*200+160+x]=mask;
        }
        append(sections,palette(image,0x7ce94,16));append(sections,palette(image,0x7f538+section*32,16));append(sections,pixels(bitmap));
    }
    output["s1/sections.bin"]=std::move(sections);output["s1/SELECT.MOD"]=resource(source,"select.mod");
    auto presentation=header("PKPR");unsigned present=0,index=0;
    for(auto [name,colors]:std::array<std::pair<const char*,size_t>,3>{{{"mill",0x7cd94},{"dds",0x7cdd4},{"swg",0x7ce14}}}) {
        if(find_shared_resource(source,name)){screen(presentation,image,colors,resource(source,name));present|=1u<<index;}
        ++index;
    }
    Bytes credits(44800,0);paint_original_text(image,credits,0x7ff58,5,5);screen(presentation,image,0x7cf14,credits);
    present|=1u<<3;
    auto reaction=resource(source,"king1");check(reaction.size()==40000,"Invalid reaction bitmap");reaction.resize(44800,0);screen(presentation,image,0x7ced4,reaction);
    const auto* archive=find_shared_resource(source,"bigdelta");check(archive,"Missing reaction archive");std::vector<RncRecord> records;std::string error;
    if(!unpack_rnc_archive(*archive,records,error))throw std::runtime_error(error);
    for(size_t i=0;i<11;++i) {
        const auto pointer=word(image,0x7cd60+i*4);check(pointer>=0x45100,"Invalid reaction record pointer");
        const size_t offset=pointer-0x45100;
        auto record=std::find_if(records.begin(),records.end(),[&](const auto& r){return r.offset==offset;});
        check(record!=records.end(),"Reaction record not found");apply_picture_delta(reaction,record->data);
        if(i==2 || i==3 || i==6 || i==7 || i==10)screen(presentation,image,0x7ced4,reaction);
    }
    if(present!=15u) {
        auto packed=header("PKP2");number(packed,present|0x3f0u);
        append(packed,std::span(presentation).subspan(8));presentation=std::move(packed);
    }
    output["s1/presentation.bin"]=std::move(presentation);
    output["s1/map_art.bin"]=map_art(source,image);
    for(int section=2;section<=5;++section) {
        const unsigned period=section==3?1:section==4?24:48;std::array<uint8_t,240> graphics{};
        for(size_t i=0;i<240;++i)graphics[i]=i;
        Bytes animation{'P','K','A','N'};number(animation,period,4);append(animation,graphics);
        for(unsigned tick=1;tick<period;++tick) {advance_world_graphics(graphics,section,tick);append(animation,graphics);}
        output["s"+std::to_string(section)+"/animation.bin"]=std::move(animation);
    }
}
}
