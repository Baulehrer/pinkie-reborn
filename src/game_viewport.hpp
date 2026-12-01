#pragma once
#include "flow.hpp"
#include "render_viewport.hpp"
namespace pinkie {
inline RenderViewport render_viewport_for(const Game& game,bool requested) {
    const bool normal=game.level && !game.ending.active &&
        !game.map_open && !game.shop_open && !game.section_select && !game.demo_active &&
        !game.presentation.active && !game.password_notice && game.state!=GameState::Title;
    if(normal && game.boss())return RenderViewport::boss(game.camera,game.boss()->background_camera,game.boss()->visual.w,requested);
    return RenderViewport::level(game.camera,game.level?game.level->w:0,requested && normal);
}
}
