// Session flow: portal entry/exit, parked-vehicle checkpoint and life loss.
// Host next/restart controls remain available for development.
#pragma once

#include <string>

#include "assets.hpp"
#include "campaign.hpp"
#include "save_progress.hpp"
#include "map_motion.hpp"
#include "camera.hpp"
#include "input.hpp"
#include "hud.hpp"
#include "objects.hpp"
#include "player.hpp"
#include "shop_room.hpp"
#include "boss1.hpp"
#include "boss2.hpp"
#include "boss3.hpp"
#include "boss4.hpp"
#include "boss5.hpp"
#include "ending.hpp"
#include "title.hpp"
#include "map_presentation.hpp"

namespace pinkie {

enum class GameState { Playing, LevelComplete, GameOver, PackComplete, Dying, Exiting, Title };

struct LevelSource { const Assets* pack; size_t index; };

struct Game {
    const Assets* assets = nullptr;
    const Assets* base_assets = nullptr;
    const auto& levels() const { return catalog_; }
    bool start_catalog(const Assets& base, std::vector<LevelSource> catalog, size_t index,
                       bool intro, uint16_t upgrades);
    Level runtime_level;
    Level* level = nullptr;
    size_t level_index = 0;
    Player player;
    ObjectPool objects;
    Boss1 boss1;
    Boss2 boss2;
    Boss3 boss3;
    Boss4 boss4;
    Boss5 boss5;
    Ending ending;
    TitleMenu title;
    DemoPlayback demo_playback;
    bool demo_active=false;
    bool title_session=false;
    bool password_notice=false;
    bool open_title();
    void give_up_from_menu(){paused=false;queued_give_up_=true;}
    bool start_from_menu(bool demo=false){return begin_campaign(demo);}
    bool open_password_from_menu(){if(!open_title())return false;title.password_open=true;title.password.fill('&');return true;}
    int ending_message=-1,ending_message_timer=250,ending_message_fade=0;
    std::array<uint16_t,32> ending_colors{};
    const Boss1* boss() const {return boss5.active?static_cast<const Boss1*>(&boss5):boss4.active?static_cast<const Boss1*>(&boss4):boss3.active?static_cast<const Boss1*>(&boss3):boss2.active?static_cast<const Boss1*>(&boss2):boss1.active?&boss1:nullptr;}
    Camera camera;
    Hud hud;
    DisplayPalette display;
    Campaign campaign;
    bool fading=false;
    bool map_enabled=false,map_open=false;
    bool section_select=false;
    int selected_section=0;
    int pending_section=-1;
    std::array<uint16_t,16> section_colors{};
    int map_section=0,map_parked_node=0;
    bool map_on_foot=false,shop_open=false;
    bool shop_room_controls=false,shop_physical=false;
    ShopRoomState shop_room_state;
    unsigned shop_selection=0;
    std::array<bool,9> shop_sold{};
    MapMotion map_cursor;
    MapPresentation map_view;
    uint32_t map_parked_frame=0x83ef2;
    int map_flag_node=0;
    bool map_retry=false;
    int map_pending_level=-1;
    void open_map();
    GameState state = GameState::Playing;
    int frame = 0;
    int deaths = 0;
    std::vector<uint8_t> egg_masks;
    bool paused = false;
    Presentation presentation;
    bool open_presentation();

    Game() = default;
    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;
    Game(Game&&) = delete;
    Game& operator=(Game&&) = delete;

    // Narrow mechanic fixtures can retain the direct on-foot entry; the app
    // enables the original fixed-pool portal sequence.
    bool start(const Assets& assets, size_t level_index,bool play_intro=false,bool jump_upgrade=false,bool weapon_upgrade=false,bool bridge_upgrade=false,bool water_upgrade=false,uint16_t extra_upgrades=0);
    void tick(const InputState& in);
    uint64_t entry_revision=0;
    SaveProgress entry_progress;
    bool restore_progress(const SaveProgress& saved);
    SaveProgress map_progress() const;

    const std::string& level_name() const;
private:
    std::vector<LevelSource> catalog_;
    InputState previous_;
    uint16_t upgrades_=0,startup_upgrades_=0;
    bool play_intro_=false;
    bool give_up_pending_=false,queued_give_up_=false;
    void enter_level(size_t index);
    void die();
    void finish_death();
    void store_progress();
    void open_shop();
    bool begin_campaign(bool demo);
    void prepare_map_art(int opening_node);
};

const char* state_name(GameState state);

}  // namespace pinkie
