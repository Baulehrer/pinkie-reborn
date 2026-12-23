#include "soundtrack.hpp"

#include "platform_paths.hpp"

#include <SDL3/SDL_log.h>

namespace pinkie {
namespace {

bool present(const std::filesystem::path& file) {
    std::error_code error;
    return std::filesystem::is_regular_file(file,error);
}

}  // namespace

Soundtrack::Scene Soundtrack::scene_of(const Game& game) {
    const bool title=game.state==GameState::Title;
    const bool silent=game.presentation.active || game.password_notice ||
        (game.ending.active && game.ending_message>=0 && game.ending_message<3) ||
        (game.map_open?game.campaign.finished()
                      :game.state==GameState::LevelComplete || game.state==GameState::PackComplete || game.state==GameState::GameOver);
    Scene scene;
    if(silent)return scene;
    scene.pack=game.map_open || title || game.ending.active?game.base_assets:game.assets;
    scene.shop=game.shop_open;scene.selection=game.section_select;scene.title=title;
    scene.password=title && game.title.password_open;
    // The title has only one music; the choice is heard afterwards.
    scene.alternate=game.title.alternate_music && (!title || scene.password);
    scene.level=game.shop_open?0:game.level_index;
    return scene;
}

std::filesystem::path Soundtrack::module_for(const Game& game,const Scene& scene) {
    const std::string mode=game.title.alternate_music?"1":"0";
    const auto originals=game.base_assets->directory()/"music";
    std::filesystem::path original;
    if(scene.title)original=originals/(scene.password?"shop-"+mode+".MOD":std::string("title.MOD"));
    else if(game.map_open || game.ending.active)original=originals/((game.map_open && !game.shop_open && !game.section_select?"map-":"shop-")+mode+".MOD");
    else if(const auto route=stage_route(game.level_name()))original=originals/((game.boss()?"boss-":"level-")+mode+"-"+std::to_string(route->section)+".MOD");
    if(!original.empty() && present(original))return original;
    // Imports without the complete original music.
    const auto folder=scene.pack->directory();
    if(game.map_open)return folder/(game.shop_open || game.section_select?"SHOP.MOD":"SELECT.MOD");
    if(scene.shop && present(folder/"SHOP.MOD"))return folder/"SHOP.MOD";
    if(scene.pack==game.base_assets && !present(folder/"LEVEL.MOD"))return folder/"WORLD1.MOD";
    return folder/"LEVEL.MOD";
}

void Soundtrack::play(const Game& game,const Scene& scene) {
    scene_=scene;
    music_.reset();
    if(!scene.pack)return;
    music_=std::make_unique<Music>();
    std::string error;
    const auto module=module_for(game,scene),effects=scene.pack->directory()/"sfx.bin";
    if(present(module) && !music_->load(path_utf8(module),error))SDL_Log("music: %s",error.c_str());
    const bool loud=present(effects) && music_->load_effects(path_utf8(effects),error);
    if(!loud)SDL_Log("no effects: %s",error.c_str());
    if((music_->loaded() || loud) && !music_->start())SDL_Log("audio: %s",SDL_GetError());
    apply(settings_);
}

void Soundtrack::apply(const SoundSettings& settings) {
    settings_=settings;
    if(!music_)return;
    music_->set_volumes(settings.volume,settings.music,settings.effects);
    music_->set_sound_profile(settings.profile,settings.stereo);
}

void Soundtrack::tick(const Game& game,bool moved) {
    if(const auto scene=scene_of(game);scene!=scene_)play(game,scene);
    if(!music_)return;
    const bool event=(moved || game.state==GameState::Title || game.map_open) && game.player.sound_event;
    music_->effect_tick(event?game.player.sound_event:1);
    music_->pump(882);  // one picture at 50 Hz
}

void Soundtrack::pause(bool paused) {if(music_)music_->pause_output(paused);}
void Soundtrack::stop() {music_.reset();scene_={};}
void Soundtrack::device_removed(uint32_t id) {if(music_ && !music_->device_removed(id))SDL_Log("audio output lost: %s",SDL_GetError());}
void Soundtrack::device_added() {if(music_ && !music_->output_active() && music_->start())apply(settings_);}

}  // namespace pinkie
