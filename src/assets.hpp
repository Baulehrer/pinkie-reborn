// Runtime asset pack for the Pinkie port (World 1).
//
// The native ADF importer produces this data pack. It is a
// plain big-endian binary format so the port needs no JSON/PNG parser:
//
//   levels.bin : "PKLV" u32 count, then per level
//                name[8] u16 w u16 h u8 ids[w*h] u16 lst_n
//                { u16 idx, u8 type }*  u16 obj_n
//                { u8 type, u16 px, u16 py, u8 m, u8 payload[16] }*
//                i16 start_px, i16 start_py
//   palette.bin: 32 * 3 bytes RGB
//   tables.bin : flag1[256] flag2[256] tile_table[256]
//   atlas.raw  : 320*192 pen indices
//   frames.bin : "PKF2" (legacy "PKFR" also readable) u32 count, per frame u16 idx u16 w u16 h
//                i16 xoff i16 yoff u32 pixel_offset u32 original_address, then pixels
//                (legacy PKFR omits original_address)
#pragma once

#include <cstdint>
#include <array>
#include <filesystem>
#include <string>
#include <vector>

namespace pinkie {

constexpr int kMapOriginX = 64;

struct ObjectRecord {
    uint8_t type = 0;
    int px = 0;                 // x*16 + 0x40 (WP04)
    int py = 0;                 // y*16
    std::vector<uint8_t> payload;
};

struct BreakableCell { size_t cell = 0; uint8_t original = 0, payload = 0; };

struct Level {
    std::string name;
    int w = 0;
    int h = 0;
    std::array<int,25> blast_cells{}; // 0x754a6/0x754d8, encoded cell+1
    std::vector<BreakableCell> breakables;
    std::vector<uint8_t> ids;                 // tile ids, row-major, stride w
    std::vector<std::pair<int, uint8_t>> lst; // sparse special tiles
    std::vector<ObjectRecord> objects;
    bool zero_collision_padding = false; // SHOP: original zero-filled 120-byte collision rows
    int start_px = 0;
    int start_py = 0;
};

struct BossArena {
    uint16_t section=0;
    Level collision;
    int16_t portal_x=0,portal_y=0,visual_x=0,visual_y=0;
    uint32_t initializer=0,phase=0,next_phase=0;
    uint16_t delay=0;
};

struct Frame {
    uint32_t address = 0;
    int index = 0;
    int width = 0;
    int height = 0;
    int x_offset = 0;
    int y_offset = 0;
    std::vector<uint8_t> pens;                // width*height pen indices
};

struct SlopeProfile {
    int32_t vx = 0, vy = 0;
    std::array<uint8_t, 16> height{};
};

struct Rgb {
    uint8_t r = 0, g = 0, b = 0;
};

struct ShopRoom {
    Level level;
    std::vector<uint8_t> atlas, classes;
    std::array<Rgb,32> palette{};
};
struct SectionScreen {
    std::vector<uint8_t> pens;
    std::array<Rgb,32> palette{};
};
struct OriginalGlyph {uint8_t character=0;std::array<uint8_t,128> pens{};};
struct TitleArtwork {
    std::array<SectionScreen,4> screens;
    std::array<Rgb,32> text_palette{};
    std::vector<OriginalGlyph> glyphs;
    std::array<std::string,30> passwords;
    std::vector<std::pair<uint16_t,uint16_t>> demo;
};
struct MapTileWrite {uint16_t cell=0;uint8_t tile=0;bool spark=false;};
using MapRevealStep=std::vector<MapTileWrite>;
struct LevelMapArtwork {
    Level level;
    int origin_x=0,origin_y=0;
    std::array<Rgb,32> palette{};
    std::array<Rgb,16> hud_palette{};
    std::vector<uint8_t> atlas;
    std::array<uint8_t,240> permutation{};
    std::array<std::array<std::vector<MapRevealStep>,4>,12> reveals;
};

class Assets {
public:
    const BossArena* boss_arena() const {return boss_arena_.collision.ids.empty()?nullptr:&boss_arena_;}
    const ShopRoom* shop_room() const {return shop_room_.level.ids.empty()?nullptr:&shop_room_;}
    const SectionScreen* section_screen(int section) const {return section>=0 && section<5 && !section_screens_[section].pens.empty()?&section_screens_[section]:nullptr;}
    const SectionScreen* ending_message(int message) const {return message>=0 && message<4 && !ending_messages_[message].pens.empty()?&ending_messages_[message]:nullptr;}
    const TitleArtwork* title_artwork() const {return title_.screens[0].pens.empty()?nullptr:&title_;}
    const SectionScreen* presentation_screen(int index) const {return index>=0 && index<10 && !presentation_[index].pens.empty()?&presentation_[index]:nullptr;}
    const LevelMapArtwork* level_map(int section) const {return section>=0 && section<5 && !level_maps_[section].level.ids.empty()?&level_maps_[section]:nullptr;}
    bool load(const std::filesystem::path& dir, std::string& error);
    Assets shop_physics() const;
    uint8_t animated_graphic(uint8_t tile,uint32_t tick) const {
        if(animation_.empty() || tile>=240)return tile_table_[tile];
        return animation_[(tick%(animation_.size()/240))*240+tile];
    }
    bool has_animation() const { return !animation_.empty(); }
    const auto& directory() const { return dir_; }

    const Level* level(const std::string& name) const;
    const Level* level_at(size_t index) const;
    size_t level_count() const { return levels_.size(); }

    const std::vector<Rgb>& palette() const { return palette_; }
    const std::vector<uint8_t>& flag1() const { return flag1_; }
    const std::vector<uint8_t>& flag2() const { return flag2_; }
    // Graphic indices (S1 base identity), distinct from tile classification flag1.
    const std::vector<uint8_t>& tile_table() const { return tile_table_; }
    const std::vector<uint8_t>& atlas() const { return atlas_; }
    const std::vector<Frame>& frames() const { return frames_; }
    const Frame* frame_at(uint32_t address) const;
    const std::vector<uint8_t>& player_sprite() const { return player_; }

    // Tile solidity exactly as the game computes it: flag2[flag1[id]] == 1.
    bool solid(uint8_t tile_id) const;
    uint8_t tile_class(uint8_t id) const { return flag1_[id]; }
    uint8_t collision_flags(uint8_t id) const { return flag2_[flag1_[id]]; }
    const SlopeProfile* slope(uint8_t classification) const {
        const auto index = slope_indices_[classification];
        return index > 0 && index < slopes_.size() ? &slopes_[index] : nullptr;
    }

private:
    BossArena boss_arena_;
    ShopRoom shop_room_;
    std::array<SectionScreen,5> section_screens_;
    std::array<SectionScreen,4> ending_messages_;
    std::array<SectionScreen,10> presentation_;
    TitleArtwork title_;
    std::array<LevelMapArtwork,5> level_maps_;
    std::vector<uint8_t> animation_;
    bool load_pack(const std::filesystem::path& dir, std::string& error);
    std::array<uint8_t, 256> slope_indices_{};
    std::array<SlopeProfile, 13> slopes_{};
    std::filesystem::path dir_;
    std::vector<Level> levels_;
    std::vector<Rgb> palette_;
    std::vector<uint8_t> flag1_, flag2_, tile_table_;
    std::vector<uint8_t> atlas_;
    std::vector<Frame> frames_;
    std::vector<uint8_t> player_;   // 16x16 pens from S1SPR16
};

}  // namespace pinkie
