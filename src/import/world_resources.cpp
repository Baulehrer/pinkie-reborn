#include "world_resources.hpp"
#include "rnc.hpp"
#include "resource_image.hpp"
#include "presentation_resources.hpp"
#include <algorithm>
#include <array>
#include <cctype>
#include <stdexcept>
namespace pinkie::import {
namespace {
void require(bool ok,const std::string& message) {if(!ok)throw std::runtime_error(message);}
struct View {
    std::span<const uint8_t> bytes;
    std::span<const uint8_t> slice(size_t at,size_t size) const {
        require(at<=bytes.size() && size<=bytes.size()-at,"Resource range exceeds source");
        return bytes.subspan(at,size);
    }
    uint32_t number(size_t at,size_t size) const {
        uint32_t value=0;for(auto b:slice(at,size))value=(value<<8)|b;return value;
    }
};
void append(Bytes& out,std::span<const uint8_t> bytes) {out.insert(out.end(),bytes.begin(),bytes.end());}
void number(Bytes& out,uint32_t value,int size) {
    for(int shift=(size-1)*8;shift>=0;shift-=8)out.push_back(value>>shift);
}
void magic(Bytes& out,const char* text) {for(int i=0;i<4;++i)out.push_back(text[i]);}
Bytes resource(const Files& files,const std::string& name) {
    auto it=files.find(name);require(it!=files.end(),"Missing resource: "+name);
    Bytes decoded;std::string error;
    if(!decode_resource(it->second,decoded,error))throw std::runtime_error(name+": "+error);
    return decoded;
}
Bytes pens(std::span<const uint8_t> bytes,size_t width,size_t height) {
    require(width>0 && width%8==0 && width<=320 && height<=4096,"Invalid planar dimensions");
    View data{bytes};const auto stride=width/8*5;
    require(height<=bytes.size()/stride,"Truncated planar graphic");
    Bytes result(width*height,0);
    for(size_t y=0;y<height;++y)for(size_t x=0;x<width;++x)for(size_t plane=0;plane<5;++plane)
        result[y*width+x]|=((data.bytes[y*stride+plane*(width/8)+x/8]>>(7-x%8))&1)<<plane;
    return result;
}
Bytes level_record(const Files& files,const std::string& name) {
    require(!name.empty() && name.size()<=8 && std::all_of(name.begin(),name.end(),[](unsigned char c){return std::isalnum(c);}),"Invalid level name");
    std::string lower=name;for(auto& c:lower)c=char(std::tolower(static_cast<unsigned char>(c)));
    auto map=resource(files,lower+".map"),list=resource(files,lower+".lst"),objects=resource(files,lower+".obj");
    require(map.size()>=2 && map[0]>0 && map[0]<=120 && map[1]>0 && map[1]<=200,"Invalid level map dimensions");
    require(map.size()==2+size_t(map[0])*map[1],"Invalid level map length");
    require(!list.empty() && list.size()==1+size_t(list[0])*4,"Invalid level list length");
    require(!objects.empty(),"Missing level object count");
    Bytes packed(8,0);std::copy(name.begin(),name.end(),packed.begin());
    number(packed,map[0],2);number(packed,map[1],2);append(packed,std::span(map).subspan(2));
    std::vector<std::pair<uint16_t,uint8_t>> cells;
    for(size_t at=1;at<list.size();at+=4) {
        require(list[at+1]<120 && list[at+2]<200,"Level list coordinate outside fixed grid");
        const uint16_t index=list[at+1]+list[at+2]*120;
        auto it=std::find_if(cells.begin(),cells.end(),[&](auto cell){return cell.first==index;});
        if(it==cells.end())cells.emplace_back(index,list[at]);else it->second=list[at];
    }
    number(packed,cells.size(),2);
    for(auto [index,type]:cells) {number(packed,index,2);packed.push_back(type);}
    number(packed,objects[0],2);size_t at=1;unsigned starts=0;uint16_t start_x=0,start_y=0;
    for(unsigned i=0;i<objects[0];++i) {
        require(at<=objects.size() && objects.size()-at>=4,"Truncated level object header");
        const auto type=objects[at],x=objects[at+1],y=objects[at+2],size=objects[at+3];
        require(size<=16 && size<=objects.size()-at-4,"Invalid level object payload");
        packed.push_back(type);number(packed,x*16+64,2);number(packed,y*16,2);packed.push_back(size);
        append(packed,std::span(objects).subspan(at+4,size));packed.insert(packed.end(),16-size,0);
        if(type==1) {++starts;start_x=x*16+64;start_y=y*16;}
        at+=4+size;
    }
    require(at==objects.size(),"Trailing level object bytes");require(starts==1,"Level must have exactly one player start");
    number(packed,start_x,2);number(packed,start_y,2);return packed;
}
struct SpriteBuffer {size_t width,gfx,mask,end;};
std::vector<SpriteBuffer> layout(int section) {
    switch(section) {
    case 1:case 5:return {{16,0x45100,0x4dd00,0},{32,0x45574,0x4dde4,0},{48,0x4af9c,0x4efec,0}};
    case 2:return {{16,0x45100,0x4dd00,0},{32,0x456b4,0x4de24,0},{48,0x48ae4,0x4e894,0}};
    case 3:return {{32,0x45100,0x4dd00,0},{48,0x47c70,0x4e5b0,0}};
    default:return {{16,0x45100,0x4dd00,0},{32,0x4518c,0x4dd1c,0},{48,0x481e8,0x4e6c8,0}};
    }
}
Bytes frames(const Files& files,const Bytes& original,int section,bool static_only=false) {
    auto memory=original;auto buffers=static_only?std::vector<SpriteBuffer>{}:layout(section);
    for(auto& buffer:buffers) {
        auto data=resource(files,"s"+std::to_string(section==5?1:section)+"spr"+std::to_string(buffer.width));
        const auto row=buffer.width/8,stride=row*5;
        require(data.size()%stride==0,"Incomplete sprite archive row");
        require(buffer.gfx<=memory.size() && data.size()<=memory.size()-buffer.gfx,"Sprite archive exceeds image");
        require(buffer.mask<=memory.size() && data.size()/5<=memory.size()-buffer.mask,"Sprite mask exceeds image");
        std::copy(data.begin(),data.end(),memory.begin()+buffer.gfx);buffer.end=buffer.gfx+data.size();
        for(size_t y=0;y<data.size()/stride;++y)for(size_t x=0;x<row;++x) {
            uint8_t mask=0;for(size_t plane=0;plane<5;++plane)mask|=data[y*stride+plane*row+x];
            memory[buffer.mask+y*row+x]=mask;
        }
    }
    const View image{original};Bytes headers,pixels;uint32_t count=0,index=0;
    for(size_t at=0;at+22<std::min(original.size(),original_image_size);at+=2) {
        const auto marker=image.number(at+10,2),stride=image.number(at+16,2);
        if(!((marker==0xf4 && stride==20)||(marker==0xf6 && stride==10)||(marker==0xf2 && stride==30)))continue;
        const auto gfx=image.number(at,4),mask=image.number(at+4,4),height=image.number(at+12,4);
        const bool pooled=gfx>=original_image_size && gfx<original.size();
        if(height<1 || height>64 || gfx>=original.size() || mask>=original.size() ||
           (!pooled && (gfx>=0xa8468 || mask>=0xa8468)))continue;
        const auto current=index++;const size_t size=stride*height;
        if(gfx>=0x212c8 && !pooled) {
            auto owner=std::find_if(buffers.begin(),buffers.end(),[&](const auto& b){return gfx>=b.gfx && gfx+size<=b.end && stride==b.width/8*5;});
            if(owner==buffers.end())continue;
            require(mask==owner->mask+(gfx-owner->gfx)/5,"Sprite mask contradicts loader layout");
        }
        require(current<=65535 && count<65536,"Too many sprite frames");
        auto decoded=pens(View{memory}.slice(gfx,size),stride*8/5,height);
        number(headers,current,2);number(headers,stride*8/5,2);number(headers,height,2);
        number(headers,image.number(at+18,2),2);number(headers,image.number(at+20,2),2);
        number(headers,pixels.size(),4);number(headers,at,4);append(pixels,decoded);++count;
    }
    require(count>0,"No sprite frames found");Bytes result;magic(result,"PKF2");number(result,count,4);
    append(result,headers);append(result,pixels);return result;
}
Bytes palette(const View& image,size_t address) {
    Bytes colors;
    for(size_t c=0;c<32;++c) {
        const auto rgb=image.number(address+c*2,2);
        colors.push_back(((rgb>>8)&15)*17);colors.push_back(((rgb>>4)&15)*17);colors.push_back((rgb&15)*17);
    }
    return colors;
}
std::string filename(const View& image,size_t address) {
    std::string name;
    for(size_t i=0;i<64;++i) {
        auto c=image.number(address+i,1);
        if(!c) {
            if(name.starts_with("DF0:"))name.erase(0,4);
            require(!name.empty() && name.find_first_of("/\\:")==std::string::npos,"Invalid game resource filename");
            for(auto& ch:name)ch=char(std::tolower(static_cast<unsigned char>(ch)));
            return name;
        }
        require(c>=32 && c<127,"Invalid character in game filename");name+=char(c);
    }
    throw std::runtime_error("Unterminated game resource filename");
}
Bytes empty_level(const std::string& name,const Bytes& map,int x,int y) {
    require(map.size()>=2 && map[0]>0 && map[1]>0 && map.size()==2+size_t(map[0])*map[1],"Invalid scene map");
    Bytes result;magic(result,"PKLV");number(result,1,4);
    Bytes label(8,0);require(name.size()<=8,"Scene name too long");std::copy(name.begin(),name.end(),label.begin());append(result,label);
    number(result,map[0],2);number(result,map[1],2);append(result,std::span(map).subspan(2));
    number(result,0,2);number(result,0,2);number(result,x,2);number(result,y,2);return result;
}
Bytes shared(const DiskSet& source,const std::string& name) {
    const auto* bytes=find_shared_resource(source,name);require(bytes,"Missing shared resource: "+name);
    Bytes decoded;std::string error;
    if(!decode_resource(*bytes,decoded,error))throw std::runtime_error(name+": "+error);
    return decoded;
}
Bytes optional_music(const DiskSet& source,const std::string& name,const std::string& primary={}) {
    if(find_shared_resource(source,name))return shared(source,name);
    if(!primary.empty() && find_shared_resource(source,primary))return shared(source,primary);
    if(find_shared_resource(source,"intro.mod"))return shared(source,"intro.mod");
    return shared(source,"world1.mod");
}

}
bool convert_level(const Files& source,const std::string& name,Bytes& record,std::string& error) {
    try {auto parsed=level_record(source,name);record=std::move(parsed);error.clear();return true;}
    catch(const std::exception& e) {error=name+": "+e.what();return false;}
}
bool convert_world_resources(const DiskSet& source,Files& output,std::string& error) {
    try {
        const auto memory=make_resource_image(source.game);const View image{memory};
        Bytes physics;magic(physics,"PKPH");append(physics,image.slice(0x6ea86,240));physics.insert(physics.end(),16,0);
        append(physics,image.slice(0x6eb76,52));append(physics,image.slice(0x6eba6,52));append(physics,image.slice(0x6ebd6,208));
        const auto sfx=image.slice(0x871dc,0x90166-0x871dc);
        const auto player_archive=resource(source.disks[0].files,"s1spr32");
        const auto player=pens(View{player_archive}.slice(488*20,32*20),32,32);
        Files parsed;
        for(int section=1;section<=5;++section) {
            const auto& files=source.disks[section==1?0:section<4?1:2].files;
            const auto prefix="s"+std::to_string(section)+"/";
            Bytes levels;magic(levels,"PKLV");number(levels,10,4);
            for(int level=1;level<=10;++level) {
                const auto name="S"+std::to_string(section)+"L"+(level<10?"0":"")+std::to_string(level);
                append(levels,level_record(files,name));
            }
            parsed[prefix+"levels.bin"]=std::move(levels);
            const auto atlas=resource(files,"sect"+std::to_string(section)+"_1");
            require(atlas.size()==38400,"Invalid world atlas size");parsed[prefix+"atlas.raw"]=pens(atlas,320,192);
            const size_t table_offset=(section-1)*80;
            const auto palette=image.number(0x97ad8+table_offset,4),classes=image.number(0x972b8+table_offset,4);
            Bytes colors;for(size_t c=0;c<32;++c) {
                const auto rgb=image.number(palette+c*2,2);
                colors.push_back(((rgb>>8)&15)*17);colors.push_back(((rgb>>4)&15)*17);colors.push_back((rgb&15)*17);
            }
            parsed[prefix+"palette.bin"]=std::move(colors);
            Bytes tables;
            append(tables,image.slice(section==1?0x97538:classes,section==1?256:240));
            if(section!=1)tables.insert(tables.end(),16,0);
            append(tables,image.slice(0x6e87c,256));
            for(int i=0;i<240;++i)tables.push_back(i);
            if(section==1)append(tables,image.slice(0x97538,16));else tables.insert(tables.end(),16,0);
            parsed[prefix+"tables.bin"]=std::move(tables);
            parsed[prefix+"frames.bin"]=frames(files,memory,section);
            parsed[prefix+"physics.bin"]=physics;parsed[prefix+"player.raw"]=player;
            parsed[prefix+"sfx.bin"]=Bytes(sfx.begin(),sfx.end());
            parsed[prefix+(section==1?"WORLD1.MOD":"LEVEL.MOD")]=resource(files,"world"+std::to_string(section)+".mod");
        }
        output=std::move(parsed);error.clear();return true;
    } catch(const std::exception& e) {error=e.what();return false;}
}
bool convert_gameplay_resources(const DiskSet& source,Files& output,std::string& error) {
    try {
        Files parsed;
        if(!convert_world_resources(source,parsed,error))return false;
        const auto memory=make_resource_image(source.game);const View image{memory};
        // Shop palette selected by original level slot 98, exporter CPU entry 0x24e.
        const auto shop_map=shared(source,"shop.map"),shop_atlas=shared(source,"shoppic");
        require(shop_map.size()>=2 && shop_map.size()==2+size_t(shop_map[0])*shop_map[1],"Invalid shop map");
        require(shop_atlas.size()==38400,"Invalid shop atlas");
        require(std::all_of(shop_map.begin()+2,shop_map.end(),[](auto tile){return tile<240;}),"Invalid shop tile");
        Bytes room;magic(room,"PKSR");number(room,shop_map[0],2);number(room,shop_map[1],2);
        append(room,std::span(shop_map).subspan(2));append(room,pens(shop_atlas,320,192));append(room,palette(image,0x97ee8));
        parsed["s1/shop_room.bin"]=std::move(room);auto collision=shared(source,"shop.col");
        require(collision.size()==240,"Invalid shop collision table");parsed["s1/shop_collision.bin"]=std::move(collision);
        parsed["s1/SHOP.MOD"]=optional_music(source,"shop.mod");
        struct Boss {size_t collision;int x,y,vx,vy;uint32_t init,phase,next;int delay;};
        const std::array<Boss,5> bosses{{
            {0x92c58,512,192,-192,112,0x68904,0x68fe8,0x68fe8,0},
            {0x92fa2,480,928,-166,0,0x69204,0x6c230,0x69822,100},
            {0x93db4,480,928,-166,-704,0x69e48,0x6c230,0x6a052,100},
            {0x94bc6,512,928,-512,0,0x6ae50,0x6c230,0x6b08a,100},
            {0x959d8,512,928,-192,-16,0x6b498,0x6c230,0x6b6fe,100}}};
        const auto static_frames=frames({},memory,1,true);
        for(int section=1;section<=5;++section) {
            const auto& boss=bosses[section-1];const size_t offset=((section-1)*20+19)*4;
            const auto& files=source.disks[section==1?0:section<4?1:2].files;
            const auto map=resource(files,filename(image,image.number(0x9192a+offset,4)));
            const auto atlas=resource(files,filename(image,image.number(0x970a0+offset,4)));
            require(atlas.size()==38400,"Invalid boss atlas");
            const auto prefix="boss"+std::to_string(section)+"/";
            parsed[prefix+"levels.bin"]=empty_level("S"+std::to_string(section)+"BOSS",map,boss.x+10,boss.y-16);
            parsed[prefix+"atlas.raw"]=pens(atlas,320,192);
            parsed[prefix+"palette.bin"]=palette(image,image.number(0x97ad8+offset,4));
            Bytes tables;append(tables,image.slice(image.number(0x972b8+offset,4),240));tables.insert(tables.end(),16,0);
            append(tables,image.slice(0x6e87c,256));for(int i=0;i<240;++i)tables.push_back(i);tables.insert(tables.end(),16,0);
            parsed[prefix+"tables.bin"]=std::move(tables);parsed[prefix+"frames.bin"]=static_frames;
            for(const auto* file:{"physics.bin","sfx.bin","player.raw"})parsed[prefix+file]=parsed.at(std::string("s1/")+file);
            parsed[prefix+"LEVEL.MOD"]=resource(files,"w"+std::to_string(section)+"boss.mod");
            const auto width=image.number(boss.collision,1),height=image.number(boss.collision+1,1);
            require(width>=1 && width<=120 && height>=1 && height<=200,"Invalid boss collision dimensions");
            Bytes arena;magic(arena,"PKBA");number(arena,section,2);number(arena,width,2);number(arena,height,2);number(arena,0,2);
            for(auto value:{boss.x,boss.y,boss.vx,boss.vy})number(arena,value,2);
            number(arena,boss.init,4);number(arena,boss.phase,4);number(arena,boss.next,4);number(arena,boss.delay,2);
            append(arena,image.slice(boss.collision+2,width*height));parsed[prefix+"boss.bin"]=std::move(arena);
        }

        // Ending room uses ordinary map/object records and static sprites.
        Files ending;
        ending["endgame.map"]=shared(source,"endgame.map");ending["endgame.obj"]=shared(source,"endgame.obj");ending["endgame.lst"]={0};
        Bytes ending_levels;magic(ending_levels,"PKLV");number(ending_levels,1,4);append(ending_levels,level_record(ending,"ENDGAME"));
        parsed["ending/levels.bin"]=std::move(ending_levels);
        const auto ending_atlas=shared(source,"endblocks");require(ending_atlas.size()==38400,"Invalid ending atlas");
        parsed["ending/atlas.raw"]=pens(ending_atlas,320,192);parsed["ending/frames.bin"]=static_frames;
        parsed["ending/palette.bin"]=palette(image,image.number(0x97ad8+97*4,4));
        Bytes ending_tables;append(ending_tables,image.slice(image.number(0x972b8+97*4,4),240));ending_tables.insert(ending_tables.end(),16,0);
        append(ending_tables,image.slice(0x6e87c,256));for(int i=0;i<240;++i)ending_tables.push_back(i);ending_tables.insert(ending_tables.end(),16,0);
        parsed["ending/tables.bin"]=std::move(ending_tables);
        for(const auto* file:{"physics.bin","sfx.bin","player.raw"})parsed[std::string("ending/")+file]=parsed.at(std::string("s1/")+file);
        parsed["ending/LEVEL.MOD"]=parsed.at("s1/SHOP.MOD");
        // Both original music families are addressed by filename tables in H2.
        Bytes title_music;size_t consumed=0;std::string why;
        if(!unpack_rnc(image.slice(0x99534,memory.size()-0x99534),title_music,consumed,why))
            throw std::runtime_error("Embedded title music: "+why);
        parsed["s1/music/title.MOD"]=std::move(title_music);
        for(int mode=0;mode<2;++mode) {
            for(int section=0;section<5;++section)for(int kind=0;kind<2;++kind) {
                const size_t table=mode==0?(kind==0?0x91748:0x9175c):(kind==0?0x9183e:0x91852);
                const auto name="s1/music/"+std::string(kind==0?"level-":"boss-")+std::to_string(mode)+"-"+std::to_string(section)+".MOD";
                if(source.game.layout==GameLayout::Rnx)
                    parsed[name]=shared(source,kind==0?"world"+std::to_string(section+1)+".mod":"w"+std::to_string(section+1)+"boss.mod");
                else {
                    const auto requested=filename(image,image.number(table+section*4,4));
                    const auto primary=kind==0?"world"+std::to_string(section+1)+".mod":"w"+std::to_string(section+1)+"boss.mod";
                    parsed[name]=optional_music(source,requested,primary);
                }
            }
            if(source.game.layout==GameLayout::Rnx) {
                parsed["s1/music/shop-"+std::to_string(mode)+".MOD"]=optional_music(source,"shop.mod");
                parsed["s1/music/map-"+std::to_string(mode)+".MOD"]=optional_music(source,"select.mod");
            } else {
                parsed["s1/music/shop-"+std::to_string(mode)+".MOD"]=optional_music(source,filename(image,mode==0?0x9178d:0x9179a),"shop.mod");
                parsed["s1/music/map-"+std::to_string(mode)+".MOD"]=optional_music(source,filename(image,mode==0?0x91770:0x9177f),"select.mod");
            }
        }
        Bytes bank;magic(bank,"PKOD");append(bank,std::span(memory).first(original_image_size));
        parsed["s1/engine.bin"]=std::move(bank);
        add_presentation_resources(source,memory,parsed);
        output=std::move(parsed);error.clear();return true;
    } catch(const std::exception& e) {error=e.what();return false;}
}

}
