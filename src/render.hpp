// 320x256 software framebuffer + the original background chain.
//
// Tile lookup chain: MAP[gr*w+gc] -> tile_table[id] -> atlas
// cell (cx = c%20, cy = c/20, 16x16 px) -> palette pen. The camera window is
// 21x13 cells cover the 320x192 viewport including pixel scroll remainders;
// writes are clipped to the playfield and preserve the HUD bands.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "assets.hpp"

namespace pinkie {
struct Boss1;
struct Ending;

class ObjectPool;
struct Player;
struct IdleOverlay;
struct PortalSequence;

uint8_t animated_s1_tile(uint8_t id, uint32_t tick);

constexpr int kScreenW = 320;
constexpr int kScreenH = 256;
constexpr int kPlayfieldH = 192;
// The Amiga screen is 320x256 with the 320x192 viewport centred vertically
// (reference screenshot lb_1.png: playfield rows 32..223, HUD bands above/below).
constexpr int kPlayfieldY = 32;

class Renderer {
public:
    explicit Renderer(int width = kScreenW);
    int width() const { return width_; }

    void clear(uint8_t pen = 0);
    void draw_boss(const Assets& assets,const Boss1& boss,const Player& player);
    void draw_level(const Assets& assets, const Level& level, int hs, int vs, uint32_t animation_tick = 0, bool animate = true);
    void draw_sprite(const Assets& assets, const Frame& frame, int x, int y);
    void draw_objects(const Assets& assets, const ObjectPool& pool, int hs, int vs);
    void draw_eggs(const Assets& assets, const ObjectPool& pool, int hs, int vs);
    void draw_portal(const Assets& assets,const PortalSequence& portal,int hs,int vs);
    void draw_ending(const Assets& assets,const Ending& ending,const Player& player);
    void draw_idle(const Assets& assets,const IdleOverlay& overlay,int hs,int vs);
    void draw_player(const Assets& assets, const Player& player, int hs, int vs);
    void put_pixel(int x, int y, uint8_t pen);

    const std::vector<uint8_t>& pens() const { return pens_; }
    bool write_ppm(const std::string& path) const;

private:
    void draw_frame(const Frame& frame, int x, int y, bool clip_playfield);
    int width_;
    std::vector<uint8_t> pens_;
};

}  // namespace pinkie
