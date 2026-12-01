#include "game_viewport.hpp"
#include <stdexcept>
int main(){
    auto check=[](bool ok){if(!ok)throw std::runtime_error("game viewport transition failed");};
    pinkie::Game game;game.camera={200,12};
    check(pinkie::render_viewport_for(game,true).width==320);
    pinkie::Level level;level.w=100;game.level=&level;
    const auto normal=[&]{const auto view=pinkie::render_viewport_for(game,true);
        check(view.width==456 && view.camera.hs==132 && game.camera.hs==200 && game.camera.vs==12);};
    normal();check(pinkie::render_viewport_for(game,false).width==320);
    // Each special screen returns to the same wide level without losing the choice.
    for(auto* flag:{&game.map_open,&game.shop_open,&game.section_select,&game.demo_active,
        &game.presentation.active,&game.password_notice,&game.ending.active}){
        *flag=true;const auto view=pinkie::render_viewport_for(game,true);
        check(view.width==320 && view.camera.hs==200 && view.camera.vs==12);
        *flag=false;normal();
    }
    game.state=pinkie::GameState::Title;check(pinkie::render_viewport_for(game,true).width==320);
    for(auto state:{pinkie::GameState::Playing,pinkie::GameState::Dying,pinkie::GameState::Exiting}){
        game.state=state;normal();
    }
    for(pinkie::Boss1* boss:{&game.boss1,static_cast<pinkie::Boss1*>(&game.boss2),static_cast<pinkie::Boss1*>(&game.boss3),static_cast<pinkie::Boss1*>(&game.boss4),static_cast<pinkie::Boss1*>(&game.boss5)}){
        boss->active=true;boss->visual.w=120;boss->background_camera={400,32};
        const auto view=pinkie::render_viewport_for(game,true);
        check(view.width==456 && view.camera.hs==132 && game.camera.hs==200 && boss->background_camera.hs==400);
        check(pinkie::render_viewport_for(game,false).width==320);
        boss->visual.w=28;check(pinkie::render_viewport_for(game,true).width==320);
        boss->active=false;normal();
    }
    level.w=28;check(pinkie::render_viewport_for(game,true).width==320);
    level.w=100;normal();
}
