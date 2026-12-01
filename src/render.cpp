#include "render.hpp"
#include "render_viewport.hpp"
#include "objects.hpp"
#include "boss1.hpp"
#include "ending.hpp"

#include <fstream>

namespace pinkie {

uint8_t animated_s1_tile(uint8_t id, uint32_t tick) {
    tick %= 48;
    struct Cycle { int start, length; uint32_t steps; };
    const Cycle cycles[] = {{140,3,tick},{160,3,tick},{180,3,tick},{200,3,tick},
        {183,3,tick/4},{203,3,tick/4},{223,4,(tick+1)/2},{227,4,(tick+1)/2},
        {231,4,tick/4},{235,4,tick/4}};
    for (const auto& c : cycles) if (id >= c.start && id < c.start + c.length)
        return static_cast<uint8_t>(c.start + (id - c.start + c.steps) % c.length);
    return id;
}

Renderer::Renderer(int width) : width_(width), pens_(static_cast<size_t>(width) * kScreenH, 0) {}

void Renderer::clear(uint8_t pen) { pens_.assign(pens_.size(), pen); }

void Renderer::put_pixel(int x, int y, uint8_t pen) {
    if (x < 0 || y < 0 || x >= width_ || y >= kScreenH) return;
    pens_[static_cast<size_t>(y) * width_ + static_cast<size_t>(x)] = pen;
}

void Renderer::draw_level(const Assets& assets, const Level& level, int hs, int vs, uint32_t animation_tick, bool animate) {
    const auto& atlas = assets.atlas();
    const auto& table = assets.tile_table();
    const int start_row = vs >> 4;
    const int start_col = hs >> 4;
    for (int r = 0; r < 13; ++r) {
        const int gr = start_row + r;
        if (gr < 0 || gr >= level.h) continue;
        for (int c = 0; c < (width_ + 15) / 16 + 1; ++c) {
            const int gc = start_col + c;
            if (gc < 0 || gc >= level.w) continue;
            const uint8_t tile = level.ids[static_cast<size_t>(gr) * level.w + gc];
            const int cell = assets.has_animation() ? assets.animated_graphic(tile,animation_tick) :
                animate && tile < 240 ? animated_s1_tile(table[tile], animation_tick) : table[tile];
            const int cx = (cell % 20) * 16;
            const int cy = (cell / 20) * 16;
            for (int y = 0; y < 16; ++y) {
                const int sy = cy + y;
                if (sy >= 192) break;
                for (int x = 0; x < 16; ++x) {
                    const int sx = cx + x;
                    if (sx >= 320) break;
                    const int screen_y = r * 16 + y - (vs & 15);
                    if (screen_y < 0 || screen_y >= kPlayfieldH) continue;
                    put_pixel(c * 16 + x - (hs & 15), kPlayfieldY + screen_y,
                              atlas[static_cast<size_t>(sy) * 320 + sx]);
                }
            }
        }
    }
}

void Renderer::draw_boss(const Assets& assets,const Boss1& boss,const Player& player){
    const auto background=RenderViewport::level(boss.background_camera,boss.visual.w,width_!=kScreenW);
    draw_level(assets,boss.visual,background.camera.hs,background.camera.vs,boss.clock,false);
    // Translate both layers equally; their relative motion belongs to the boss logic.
    const int shift=background.camera.hs-boss.background_camera.hs;
    const int hs=boss.actor_camera.hs+boss.camera_shake.offset+shift,vs=boss.actor_camera.vs;
    const bool player_first=(assets.boss_arena() && assets.boss_arena()->section!=1) || boss.portal.mode;
    if(player_first)draw_player(assets,player,hs,vs);
    for(const auto& actor:boss.actors){
        if(actor.frame==0x6eca6)continue;
        if(const auto* frame=assets.frame_at(actor.frame))draw_frame(*frame,actor.x+frame->x_offset-hs-kMapOriginX,kPlayfieldY+actor.y+frame->y_offset-vs,true);
    }
    if(!player_first)draw_player(assets,player,hs,vs);
    draw_portal(assets,boss.portal,hs,vs);
}
void Renderer::draw_ending(const Assets& assets,const Ending& ending,const Player& player){
    draw_level(assets,ending.visual,ending.background_camera.hs,ending.background_camera.vs,ending.clock,false);
    if(!ending.portal.mode)draw_portal(assets,ending.portal,ending.actor_camera.hs,ending.actor_camera.vs);
    const auto& v=ending.parked;
    auto draw=[&](uint32_t address,int x,int y){if(const auto* f=assets.frame_at(address))draw_frame(*f,x+f->x_offset-ending.actor_camera.hs-64,kPlayfieldY+y+f->y_offset-ending.actor_camera.vs,true);};
    if(v.active){draw(v.body_frame,v.x>>16,(v.y>>16)+v.charge);draw(v.wheel_frame,v.anchor_x,v.anchor_y);draw(v.lower_frame,v.target_x,v.target_y+v.charge);}
    if(v.active)draw(v.flap_frame,v.flap_x,v.flap_y);
    draw_player(assets,player,ending.actor_camera.hs,ending.actor_camera.vs);
    if(ending.portal.mode)draw_portal(assets,ending.portal,ending.actor_camera.hs,ending.actor_camera.vs);
    for(const auto& a:ending.actors)if(a.frame!=0x6eca6)draw(a.frame,a.x,a.y);
}

void Renderer::draw_sprite(const Assets& assets, const Frame& frame, int x, int y) {
    (void)assets;
    draw_frame(frame, x, y, false);
}

void Renderer::draw_frame(const Frame& frame, int x, int y, bool clip_playfield) {
    if (frame.pens.size() != static_cast<size_t>(frame.width) * frame.height) return;
    for (int fy = 0; fy < frame.height; ++fy) {
        if (clip_playfield && (y + fy < kPlayfieldY || y + fy >= kPlayfieldY + kPlayfieldH)) continue;
        for (int fx = 0; fx < frame.width; ++fx) {
            const uint8_t pen = frame.pens[static_cast<size_t>(fy) * frame.width + fx];
            if (pen == 0) continue;  // pen 0 = transparent in this game's sprite data
            put_pixel(x + fx, y + fy, pen);
        }
    }
}

void Renderer::draw_objects(const Assets& assets, const ObjectPool& pool, int hs, int vs) {
    auto draw = [&](const GameObject& obj) {
        if (!obj.active || (width_==kScreenW && !obj.visible)) return;
        if (const auto* frame = assets.frame_at(static_cast<uint32_t>(obj.frame))) {
            draw_frame(*frame, obj.x + frame->x_offset - hs - kMapOriginX,
                       kPlayfieldY + obj.y + frame->y_offset - vs, true);
        }
    };
    if(pool.pooled()){for(const auto& obj:pool.pooled_draw())draw(obj);for(const auto& part:pool.vehicle_parts())draw(part);return;}
    for (const auto& obj : pool.objects()) if (obj.type != 2) draw(obj);
    for (const auto& part : pool.actor_parts()) draw(part);
    for(const auto& s:pool.walker_shots())if(s.active){GameObject shot;shot.frame=static_cast<int>(s.frame);shot.x=s.x>>16;shot.y=s.y>>16;shot.visible=s.flags&0x80000000;draw(shot);}
    for(const auto& p:pool.hazard_particles())if(p.active){GameObject part;part.frame=0x701d4;part.x=p.x>>16;part.y=p.y>>16;draw(part);}
    for (const auto& child : pool.children()) draw(child);
    for(const auto& fragment:pool.fragments())if(fragment.active) {
        if(const auto* frame=assets.frame_at(0x6fbfc))
            draw_frame(*frame,(fragment.x>>16)+frame->x_offset-hs-kMapOriginX,kPlayfieldY+(fragment.y>>16)+frame->y_offset-vs,true);
    }
    for (const auto& part : pool.vehicle_parts()) draw(part);
}

void Renderer::draw_eggs(const Assets& assets, const ObjectPool& pool, int hs, int vs) {
    for (const auto& obj : pool.objects()) {
        if (obj.type != 2 || !obj.active || (width_==kScreenW && !obj.visible)) continue;
        if (const auto* frame = assets.frame_at(static_cast<uint32_t>(obj.frame)))
            draw_frame(*frame, obj.x + frame->x_offset - hs - kMapOriginX,
                       kPlayfieldY + obj.y + frame->y_offset - vs, true);
    }
}

void Renderer::draw_portal(const Assets& assets,const PortalSequence& portal,int hs,int vs) {
    for(const auto& actor:portal.actors)if(actor.frame!=0x6eca6) {
        if(const auto* frame=assets.frame_at(actor.frame))
            draw_frame(*frame,(actor.x>>16)+frame->x_offset-hs-kMapOriginX,
                kPlayfieldY+(actor.y>>16)+frame->y_offset-vs+(actor.frame==0x6f5e2?portal.frame_shift:0),true);
    }
}
void Renderer::draw_idle(const Assets& assets,const IdleOverlay& eye,int hs,int vs) {
    if(!eye.active())return;
    if(const auto* frame=assets.frame_at(eye.frame))
        draw_frame(*frame,(eye.x>>16)+eye.dx-hs-kMapOriginX,kPlayfieldY+(eye.y>>16)+eye.dy-vs,true);
}

void Renderer::draw_player(const Assets& assets, const Player& player, int hs, int vs) {
    if(player.frame_address==0x6eca6)return;
    const int x = (player.x >> 16) - hs - kMapOriginX;
    const int y = (player.y >> 16) - vs;
    if (const auto* frame = assets.frame_at(player.frame_address)) {
        draw_frame(*frame, x + frame->x_offset, kPlayfieldY + y + frame->y_offset, true);
        return;
    }
    // Legacy PKFR packs have no address lookup; retain their old preview sprite.
    const auto& sprite = assets.player_sprite();
    if (sprite.size() < 1024) return;
    constexpr int kSize = 32;
    // collision box is 48x48 anchored at +24/+24 (H2:0xfb6c), so the sprite
    // centre sits 8 px inside the box corner
    const int ox = x + 24 - kSize / 2;
    const int oy = y + 24 - kSize / 2;
    for (int sy = 0; sy < kSize; ++sy) {
        for (int sx = 0; sx < kSize; ++sx) {
            const uint8_t pen = sprite[static_cast<size_t>(sy) * kSize + sx];
            if (pen == 0) continue;
            put_pixel(ox + sx, kPlayfieldY + oy + sy, pen);
        }
    }
}

bool Renderer::write_ppm(const std::string& path) const {
    std::ofstream out(path, std::ios::binary);
    if (!out) return false;
    out << "P6\n" << width_ << ' ' << kScreenH << "\n255\n";
    // pen indices are written as greyscale so the file stays self-describing;
    // callers that need colours apply the palette themselves.
    for (uint8_t pen : pens_) {
        const char rgb[3] = {static_cast<char>(pen), static_cast<char>(pen),
                             static_cast<char>(pen)};
        out.write(rgb, 3);
    }
    return static_cast<bool>(out);
}

}  // namespace pinkie
