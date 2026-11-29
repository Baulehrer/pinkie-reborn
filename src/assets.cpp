#include "assets.hpp"
#include "original_data.hpp"
#include "platform_paths.hpp"

#include <algorithm>
#include <cstring>
#include <fstream>
#include <set>

namespace pinkie {
namespace {

bool read_file(const std::filesystem::path& path, std::vector<uint8_t>& out) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return false;
    out.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    return !in.bad();
}

bool valid_pens(const std::vector<uint8_t>& pens) {
    return std::all_of(pens.begin(), pens.end(), [](uint8_t pen) { return pen < 32; });
}

uint16_t be16(const uint8_t* p) { return static_cast<uint16_t>((p[0] << 8) | p[1]); }
int16_t bes16(const uint8_t* p) { return static_cast<int16_t>(be16(p)); }
uint32_t be32(const uint8_t* p) {
    return (static_cast<uint32_t>(p[0]) << 24) | (static_cast<uint32_t>(p[1]) << 16) |
           (static_cast<uint32_t>(p[2]) << 8) | p[3];
}

}  // namespace

bool Assets::solid(uint8_t tile_id) const {
    if (flag1_.size() != 256 || flag2_.size() != 256) return false;
    return flag2_[flag1_[tile_id]] == 1;
}

bool Assets::load(const std::filesystem::path& dir, std::string& error) {
    // Parse into a temporary pack: a failed reload must preserve the live assets.
    Assets parsed;
    if (!parsed.load_pack(dir, error)) return false;
    std::vector<uint8_t> bank;
    if (!read_original_data(dir / "engine.bin", bank) &&
        !read_original_data(dir.parent_path() / "s1" / "engine.bin", bank)) {
        error = "Original data missing or invalid; please import the ADF disks again";
        return false;
    }
    original_data = std::move(bank);
    *this = std::move(parsed);
    error.clear();
    return true;
}

bool Assets::load_pack(const std::filesystem::path& dir, std::string& error) {
    dir_ = dir;
    std::vector<uint8_t> buf;

    if (!read_file(dir / "levels.bin", buf)) {
        error = "levels.bin missing in " + path_utf8(dir);
        return false;
    }
    if (buf.size() < 8 || std::memcmp(buf.data(), "PKLV", 4) != 0) {
        error = "levels.bin: bad magic";
        return false;
    }
    size_t pos = 8;
    const uint32_t count = be32(buf.data() + 4);
    levels_.clear();
    std::set<std::string> names;
    if (!count) { error = "levels.bin: empty pack"; return false; }
    for (uint32_t i = 0; i < count; ++i) {
        if (pos + 12 > buf.size()) { error = "levels.bin: truncated header"; return false; }
        Level lv;
        lv.name.assign(reinterpret_cast<const char*>(buf.data() + pos), 8);
        lv.name = lv.name.c_str();
        if (lv.name.empty() || !names.insert(lv.name).second) {
            error = "levels.bin: empty or duplicate level name";
            return false;
        }
        pos += 8;
        lv.w = be16(buf.data() + pos);
        lv.h = be16(buf.data() + pos + 2);
        pos += 4;
        if (!lv.w || !lv.h) { error = "levels.bin: zero dimensions"; return false; }
        const size_t cells = static_cast<size_t>(lv.w) * static_cast<size_t>(lv.h);
        if (pos + cells + 2 > buf.size()) { error = "levels.bin: truncated grid"; return false; }
        lv.ids.assign(buf.begin() + static_cast<long>(pos),
                      buf.begin() + static_cast<long>(pos + cells));
        pos += cells;
        const uint16_t lst_n = be16(buf.data() + pos);
        pos += 2;
        for (uint16_t k = 0; k < lst_n; ++k) {
            if (pos + 3 > buf.size()) { error = "levels.bin: truncated lst"; return false; }
            lv.lst.emplace_back(be16(buf.data() + pos), buf[pos + 2]);
            pos += 3;
        }
        if (pos + 2 > buf.size()) { error = "levels.bin: truncated obj count"; return false; }
        const uint16_t obj_n = be16(buf.data() + pos);
        pos += 2;
        for (uint16_t k = 0; k < obj_n; ++k) {
            if (pos + 22 > buf.size()) { error = "levels.bin: truncated obj"; return false; }
            ObjectRecord rec;
            rec.type = buf[pos];
            rec.px = be16(buf.data() + pos + 1);
            rec.py = be16(buf.data() + pos + 3);
            const uint8_t m = buf[pos + 5];
            if (m > 16) { error = "levels.bin: object payload exceeds record"; return false; }
            rec.payload.assign(buf.begin() + static_cast<long>(pos + 6),
                               buf.begin() + static_cast<long>(pos + 6 + m));
            lv.objects.push_back(std::move(rec));
            pos += 22;
        }
        if (pos + 4 > buf.size()) { error = "levels.bin: truncated start"; return false; }
        lv.start_px = bes16(buf.data() + pos);
        lv.start_py = bes16(buf.data() + pos + 2);
        pos += 4;
        levels_.push_back(std::move(lv));
    }

    if (!read_file(dir / "palette.bin", buf) || buf.size() < 96) {
        error = "palette.bin missing or short";
        return false;
    }
    palette_.clear();
    for (int i = 0; i < 32; ++i) {
        palette_.push_back(Rgb{buf[i * 3], buf[i * 3 + 1], buf[i * 3 + 2]});
    }

    if (!read_file(dir / "tables.bin", buf) || buf.size() != 768) {
        error = "tables.bin missing or invalid length";
        return false;
    }
    flag1_.assign(buf.begin(), buf.begin() + 256);
    flag2_.assign(buf.begin() + 256, buf.begin() + 512);
    tile_table_.assign(buf.begin() + 512, buf.begin() + 768);

    if (!read_file(dir / "physics.bin", buf) || buf.size() != 572 ||
        std::memcmp(buf.data(), "PKPH", 4) != 0) {
        error = "physics.bin missing or invalid";
        return false;
    }
    for (size_t i = 0; i < 256; ++i) {
        if (buf[4 + i] >= slopes_.size()) { error = "physics.bin: bad slope index"; return false; }
        slope_indices_[i] = buf[4 + i];
    }
    for (size_t i = 0; i < slopes_.size(); ++i) {
        slopes_[i].vx = static_cast<int32_t>(be32(buf.data() + 260 + i * 4));
        slopes_[i].vy = static_cast<int32_t>(be32(buf.data() + 312 + i * 4));
        std::copy_n(buf.begin() + static_cast<long>(364 + i * 16), 16, slopes_[i].height.begin());
    }

    if (!read_file(dir / "atlas.raw", buf) || buf.size() < 320u * 192u) {
        error = "atlas.raw missing or short";
        return false;
    }
    atlas_.assign(buf.begin(), buf.begin() + 320 * 192);
    if (!valid_pens(atlas_)) { error = "atlas.raw: invalid palette index"; return false; }

    if (!read_file(dir / "player.raw", buf) || buf.size() < 1024) {
        error = "player.raw missing or short";
        return false;
    }
    player_.assign(buf.begin(), buf.begin() + 1024);
    if (!valid_pens(player_)) { error = "player.raw: invalid palette index"; return false; }

    if (!read_file(dir / "frames.bin", buf) || buf.size() < 8 ||
        (std::memcmp(buf.data(), "PKFR", 4) != 0 && std::memcmp(buf.data(), "PKF2", 4) != 0)) {
        error = "frames.bin missing or bad magic";
        return false;
    }
    const size_t record_bytes = std::memcmp(buf.data(), "PKF2", 4) == 0 ? 18 : 14;
    const uint32_t frame_count = be32(buf.data() + 4);
    size_t fpos = 8;
    if (frame_count > (buf.size() - 8) / record_bytes) {
        error = "frames.bin: truncated frame table";
        return false;
    }
    const size_t pixel_base = 8 + static_cast<size_t>(frame_count) * record_bytes;
    const size_t pixel_size = buf.size() - pixel_base;
    frames_.clear();
    for (uint32_t i = 0; i < frame_count; ++i) {
        if (fpos + record_bytes > buf.size()) { error = "frames.bin: truncated"; return false; }
        Frame f;
        f.index = be16(buf.data() + fpos);
        f.width = be16(buf.data() + fpos + 2);
        f.height = be16(buf.data() + fpos + 4);
        f.x_offset = bes16(buf.data() + fpos + 6);
        f.y_offset = bes16(buf.data() + fpos + 8);
        const uint32_t off = be32(buf.data() + fpos + 10);
        if (record_bytes == 18) f.address = be32(buf.data() + fpos + 14);
        fpos += record_bytes;
        const size_t bytes = static_cast<size_t>(f.width) * static_cast<size_t>(f.height);
        if (off > pixel_size || bytes > pixel_size - off) { error = "frames.bin: pixel overflow"; return false; }
        f.pens.assign(buf.begin() + static_cast<long>(pixel_base + off),
                      buf.begin() + static_cast<long>(pixel_base + off + bytes));
        if (!valid_pens(f.pens)) {
            error = "frames.bin: invalid palette index";
            return false;
        }
        frames_.push_back(std::move(f));
    }
    std::error_code animation_error;
    const auto animation_path=dir/"animation.bin";
    const bool has_animation_file=std::filesystem::exists(animation_path,animation_error);
    if(animation_error){error="cannot inspect animation.bin";return false;}
    if(has_animation_file){
        if(!read_file(animation_path,buf) || buf.size()<8 || std::memcmp(buf.data(),"PKAN",4)!=0){
            error="animation.bin: invalid header";return false;
        }
        const auto period=be32(buf.data()+4);
        if(!period || period>768 || buf.size()!=8+size_t(period)*240){
            error="animation.bin: invalid length";return false;
        }
        animation_.assign(buf.begin()+8,buf.end());
        if(std::any_of(animation_.begin(),animation_.end(),[](auto id){return id>=240;})){
            error="animation.bin: invalid graphic";return false;
        }
    }
    std::error_code room_error;
    const auto room_path=dir/"shop_room.bin";
    const bool has_room=std::filesystem::exists(room_path,room_error);
    if(room_error){error="cannot inspect shop_room.bin";return false;}
    if(has_room){
        if(!read_file(room_path,buf) || buf.size()<8 || std::memcmp(buf.data(),"PKSR",4)!=0){
            error="shop_room.bin: invalid header";return false;
        }
        auto& room=shop_room_;
        room.level.name="SHOP";room.level.w=be16(buf.data()+4);room.level.h=be16(buf.data()+6);
        const size_t cells=size_t(room.level.w)*room.level.h;
        if(!cells || !room.level.w || !room.level.h || buf.size()!=8+cells+320*192+96){
            error="shop_room.bin: invalid dimensions or length";return false;
        }
        room.level.ids.assign(buf.begin()+8,buf.begin()+8+cells);
        room.atlas.assign(buf.begin()+8+cells,buf.begin()+8+cells+320*192);
        if(std::any_of(room.level.ids.begin(),room.level.ids.end(),[](auto id){return id>=240;}) ||
           !valid_pens(room.atlas)){
            error="shop_room.bin: invalid tile or pen";return false;
        }
        const auto collision_path=dir/"shop_collision.bin";
        const bool has_collision=std::filesystem::exists(collision_path,room_error);
        if(room_error){error="cannot inspect shop_collision.bin";return false;}
        if(has_collision){
            if(!read_file(collision_path,room.classes) || room.classes.size()!=240){
                error="shop_collision.bin: invalid length";return false;
            }
            room.classes.resize(256,0);
        }
        const size_t palette=8+cells+320*192;
        for(size_t i=0;i<32;++i)room.palette[i]={buf[palette+i*3],buf[palette+i*3+1],buf[palette+i*3+2]};
    }
    section_screens_={};
    const bool has_sections=std::filesystem::exists(dir/"sections.bin",room_error);
    if(room_error){error="cannot inspect sections.bin";return false;}
    if(has_sections){
        constexpr size_t cells=320*224,stride=96+cells;
        if(!read_file(dir/"sections.bin",buf) || buf.size()!=8+5*stride || std::memcmp(buf.data(),"PKSC",4)!=0 || be16(buf.data()+4)!=320 || be16(buf.data()+6)!=224){error="sections.bin: invalid header or length";return false;}
        for(size_t section=0;section<5;++section){
            auto& screen=section_screens_[section];const size_t start=8+section*stride;
            for(size_t i=0;i<32;++i)screen.palette[i]={buf[start+i*3],buf[start+i*3+1],buf[start+i*3+2]};
            screen.pens.assign(buf.begin()+start+96,buf.begin()+start+stride);
            if(!valid_pens(screen.pens)){error="sections.bin: invalid pen";return false;}
        }
    }
    ending_messages_={};
    const bool has_messages=std::filesystem::exists(dir/"messages.bin",room_error);
    if(room_error){error="cannot inspect messages.bin";return false;}
    if(has_messages){
        constexpr size_t cells=320*224,stride=96+cells;
        if(!read_file(dir/"messages.bin",buf) || buf.size()!=8+4*stride || std::memcmp(buf.data(),"PKEM",4)!=0 || be16(buf.data()+4)!=320 || be16(buf.data()+6)!=224){error="messages.bin: invalid header or length";return false;}
        for(size_t message=0;message<4;++message){
            auto& screen=ending_messages_[message];const size_t start=8+message*stride;
            for(size_t i=0;i<32;++i)screen.palette[i]={buf[start+i*3],buf[start+i*3+1],buf[start+i*3+2]};
            screen.pens.assign(buf.begin()+start+96,buf.begin()+start+stride);
            if(!valid_pens(screen.pens)){error="messages.bin: invalid pen";return false;}
        }
    }
    presentation_={};
    const bool has_presentation=std::filesystem::exists(dir/"presentation.bin",room_error);
    if(room_error){error="cannot inspect presentation.bin";return false;}
    if(has_presentation){
        constexpr size_t cells=320*224,stride=96+cells;
        if(!read_file(dir/"presentation.bin",buf) || (buf.size()!=8+4*stride && buf.size()!=8+6*stride && buf.size()!=8+10*stride) || std::memcmp(buf.data(),"PKPR",4)!=0 || be16(buf.data()+4)!=320 || be16(buf.data()+6)!=224){error="presentation.bin: invalid header or length";return false;}
        for(size_t index=0;index<(buf.size()-8)/stride;++index){
            auto& screen=presentation_[index];const size_t start=8+index*stride;
            for(size_t i=0;i<32;++i)screen.palette[i]={buf[start+i*3],buf[start+i*3+1],buf[start+i*3+2]};
            screen.pens.assign(buf.begin()+start+96,buf.begin()+start+stride);
            if(!valid_pens(screen.pens)){error="presentation.bin: invalid pen";return false;}
        }
    }
    title_={};
    const bool has_title=std::filesystem::exists(dir/"title.bin",room_error);
    if(room_error){error="cannot inspect title.bin";return false;}
    if(has_title){
        constexpr size_t cells=320*224;
        if(!read_file(dir/"title.bin",buf) || buf.size()<10+192+4*cells+240+2 || std::memcmp(buf.data(),"PKTM",4)!=0 || be16(buf.data()+4)!=320 || be16(buf.data()+6)!=224){error="title.bin: invalid header or length";return false;}
        const size_t glyphs=be16(buf.data()+8);size_t cursor=10+192+4*cells;
        if(!glyphs || glyphs>64 || buf.size()<cursor+glyphs*129+240+2){error="title.bin: invalid glyph count";return false;}
        for(size_t i=0;i<32;++i)title_.text_palette[i]={buf[106+i*3],buf[107+i*3],buf[108+i*3]};
        for(size_t s=0;s<4;++s){auto& screen=title_.screens[s];for(size_t i=0;i<32;++i)screen.palette[i]={buf[10+i*3],buf[11+i*3],buf[12+i*3]};screen.pens.assign(buf.begin()+202+s*cells,buf.begin()+202+(s+1)*cells);if(!valid_pens(screen.pens)){error="title.bin: invalid pen";return false;}}
        std::set<uint8_t> characters;
        for(size_t i=0;i<glyphs;++i){OriginalGlyph glyph;glyph.character=buf[cursor++];if(!characters.insert(glyph.character).second){error="title.bin: duplicate glyph";return false;}for(auto& pen:glyph.pens){pen=buf[cursor++];if(pen>=16){error="title.bin: invalid glyph pen";return false;}}title_.glyphs.push_back(glyph);}
        for(auto& password:title_.passwords){password.assign(reinterpret_cast<const char*>(buf.data()+cursor),8);cursor+=8;for(auto c:password)if(c<'A' || c>'Z'){error="title.bin: invalid password";return false;}}
        const size_t records=be16(buf.data()+cursor);cursor+=2;
        if(!records || records>250 || buf.size()!=cursor+records*4){error="title.bin: invalid demo length";return false;}
        for(size_t i=0;i<records;++i){const auto control=be16(buf.data()+cursor);const auto duration=be16(buf.data()+cursor+2);cursor+=4;if(control&~0x8f){error="title.bin: invalid demo control";return false;}title_.demo.push_back({control,duration});}
    }
    level_maps_={};
    const bool has_maps=std::filesystem::exists(dir/"map_art.bin",room_error);
    if(room_error){error="cannot inspect map_art.bin";return false;}
    if(has_maps){
        if(!read_file(dir/"map_art.bin",buf) || buf.size()<56 || std::memcmp(buf.data(),"PKLM",4)!=0 || be16(buf.data()+4)!=1 || be16(buf.data()+6)!=5){error="map_art.bin: invalid header";return false;}
        std::array<Rgb,16> hud;for(size_t i=0;i<16;++i)hud[i]={buf[8+i*3],buf[9+i*3],buf[10+i*3]};
        size_t pos=56;
        for(auto& map:level_maps_){
            if(buf.size()-pos<104){error="map_art.bin: truncated map header";return false;}
            map.level.w=be16(buf.data()+pos);map.level.h=be16(buf.data()+pos+2);map.origin_x=bes16(buf.data()+pos+4);map.origin_y=bes16(buf.data()+pos+6);pos+=8;
            const size_t cells=size_t(map.level.w)*map.level.h;
            if(map.level.w<21 || map.level.w>120 || map.level.h<13 || map.level.h>200 || buf.size()-pos<96+320*192+cells+240){error="map_art.bin: invalid dimensions or length";return false;}
            map.hud_palette=hud;for(size_t i=0;i<32;++i)map.palette[i]={buf[pos+i*3],buf[pos+i*3+1],buf[pos+i*3+2]};pos+=96;
            map.atlas.assign(buf.begin()+pos,buf.begin()+pos+320*192);pos+=320*192;
            map.level.ids.assign(buf.begin()+pos,buf.begin()+pos+cells);pos+=cells;
            if(!valid_pens(map.atlas) || std::any_of(map.level.ids.begin(),map.level.ids.end(),[](auto n){return n>=240;})){error="map_art.bin: invalid pixel or tile";return false;}
            std::set<uint8_t> permutation;
            for(auto& p:map.permutation){p=buf[pos++];permutation.insert(p);}
            if(permutation.size()!=240 || *permutation.rbegin()!=239){error="map_art.bin: invalid permutation";return false;}
            for(auto& node:map.reveals)for(auto& direction:node){
                if(buf.size()-pos<2){error="map_art.bin: truncated reveal";return false;}
                const auto steps=be16(buf.data()+pos);pos+=2;
                if(steps>1024){error="map_art.bin: invalid step count";return false;}
                for(size_t s=0;s<steps;++s){
                    if(buf.size()-pos<2){error="map_art.bin: truncated step";return false;}
                    const auto writes=be16(buf.data()+pos);pos+=2;
                    if(!writes || writes>1024 || buf.size()-pos<size_t(writes)*4){error="map_art.bin: invalid write count";return false;}
                    MapRevealStep step;
                    for(size_t n=0;n<writes;++n){const auto cell=be16(buf.data()+pos);const auto tile=buf[pos+2],spark=buf[pos+3];pos+=4;if(cell>=cells || tile>=240 || spark>1){error="map_art.bin: invalid write";return false;}step.push_back({cell,tile,bool(spark)});}
                    direction.push_back(std::move(step));
                }
            }
        }
        if(pos!=buf.size()){error="map_art.bin: trailing data";return false;}
    }
    boss_arena_={};
    if(std::filesystem::exists(dir/"boss.bin")){
        if(!read_file(dir/"boss.bin",buf) || buf.size()<34 || std::memcmp(buf.data(),"PKBA",4)!=0){error="boss.bin: invalid header";return false;}
        auto& arena=boss_arena_;arena.section=be16(buf.data()+4);
        auto& collision=arena.collision;collision.w=be16(buf.data()+6);collision.h=be16(buf.data()+8);
        if(arena.section<1 || arena.section>5 || collision.w<1 || collision.w>120 || collision.h<1 || collision.h>200 || be16(buf.data()+10)!=0 || buf.size()!=34+size_t(collision.w)*collision.h){error="boss.bin: invalid arena";return false;}
        arena.portal_x=static_cast<int16_t>(be16(buf.data()+12));arena.portal_y=static_cast<int16_t>(be16(buf.data()+14));
        arena.visual_x=static_cast<int16_t>(be16(buf.data()+16));arena.visual_y=static_cast<int16_t>(be16(buf.data()+18));
        arena.initializer=be32(buf.data()+20);arena.phase=be32(buf.data()+24);arena.next_phase=be32(buf.data()+28);arena.delay=be16(buf.data()+32);
        if(!arena.initializer || !arena.phase || !arena.next_phase){error="boss.bin: missing phase";return false;}
        collision.ids.assign(buf.begin()+34,buf.end());collision.zero_collision_padding=true;
        collision.name="S"+std::to_string(arena.section)+"BOSS";
        collision.start_px=arena.portal_x+10;collision.start_py=arena.portal_y-16;
    }
    return true;
}

Assets Assets::shop_physics() const {
    Assets result=*this;
    if(shop_room_.classes.size()==256)result.flag1_=shop_room_.classes;
    return result;
}

const Frame* Assets::frame_at(uint32_t address) const {
    if (address == 0) return nullptr;
    for (const auto& f : frames_) if (f.address == address) return &f;
    return nullptr;
}

const Level* Assets::level(const std::string& name) const {
    for (const auto& lv : levels_) {
        if (lv.name == name) return &lv;
    }
    return nullptr;
}

const Level* Assets::level_at(size_t index) const {
    return index < levels_.size() ? &levels_[index] : nullptr;
}

}  // namespace pinkie
