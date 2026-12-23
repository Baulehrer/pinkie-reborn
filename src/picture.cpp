#include "picture.hpp"

#include "display.hpp"
#include "game_viewport.hpp"
#include "hud.hpp"

namespace pinkie {
namespace {

// Levels and maps leave the first lines empty, the title and the credits the last ones.
constexpr int kEmpty=32;

Picture::Area used_area(const Game& game,int width) {
    const Picture::Area above{0,0,width,kScreenH-kEmpty},below{0,kEmpty,width,kScreenH-kEmpty},all{0,0,width,kScreenH};
    if(game.presentation.active || game.password_notice || game.state==GameState::Title)return above;
    if(game.ending.active && game.ending_message>=0)return all;
    if(game.map_open) {
        const bool map=!game.section_select && !game.shop_open && game.base_assets->level_map(game.map_section);
        return map?below:all;
    }
    return {0,kEmpty,width==kScreenW?kDisplayW:width,kScreenH-kEmpty};
}

}  // namespace

void Picture::draw(const Game& game,bool wide,const MapOverview& overview) {
    paint(game,wide,overview);
    area_=used_area(game,width());
}

void Picture::paint(const Game& game,bool wide,const MapOverview& overview) {
    const auto view=render_viewport_for(game,wide);
    if(renderer_.width()!=view.width)renderer_=Renderer(view.width);
    const Assets& base=*game.base_assets;
    if(game.presentation.active) {game.presentation.draw(base,pixels_);return;}
    if(game.password_notice) {game.title.draw_notice(*base.title_artwork(),game.campaign.completed_sections,pixels_);return;}
    if(game.state==GameState::Title) {game.title.draw(*base.title_artwork(),pixels_);return;}
    if(game.ending.active && game.ending_message>=0) {draw_ending_message(game,pixels_);return;}
    if(game.map_open) {draw_map_screen(game,pixels_,overview);return;}

    const int hs=view.camera.hs,vs=view.camera.vs;
    const auto* boss=game.boss();
    renderer_.clear(0);
    if(game.ending.active)renderer_.draw_ending(*game.assets,game.ending,game.player);
    else if(boss)renderer_.draw_boss(*game.assets,*boss,game.player);
    else renderer_.draw_level(*game.assets,*game.level,hs,vs,game.player.physics_tick,game.assets==&base);
    if(!game.ending.active) {
        renderer_.draw_portal(*game.assets,game.objects.portal(),hs,vs);
        renderer_.draw_objects(*game.assets,game.objects,hs,vs);
        if(!boss)renderer_.draw_player(*game.assets,game.player,hs,vs);
        renderer_.draw_eggs(*game.assets,game.objects,hs,vs);
        renderer_.draw_idle(*game.assets,game.objects.idle_overlay(),hs,vs);
    }
    draw_hud(renderer_,game.hud,view.hud_offset);
    convert_display(renderer_,game.display,pixels_);
}

}  // namespace pinkie
