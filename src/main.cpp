// Pinkie Reborn - native Amiga game port.
//
//   ./build/pinkie                       import disks if needed, then open the title
//   ./build/pinkie --level S1L03         start at another level
//   ./build/pinkie --screenshot out.ppm  render one frame headless and exit
//   ./build/pinkie --frames 300 --trace trace.txt   run headless, log positions
#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <memory>
#include <map>
#include <string>
#include <vector>
#include "atomic_file.hpp"
#ifdef _WIN32
#include <SDL3/SDL_main.h>
#endif

#include <SDL3/SDL.h>
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

#include "assets.hpp"
#include "import_wizard.hpp"
#include "import/user_imports.hpp"
#include "audio.hpp"
#include "settings.hpp"
#include "options_menu.hpp"
#include "screen_effects.hpp"
#include "sharp_scaler.hpp"
#include "sound_preview.hpp"
#include "camera.hpp"
#include "game_viewport.hpp"
#include "focus_pause.hpp"
#include "save_dialog.hpp"
#include "save_slots.hpp"
#include "screen_texture.hpp"
#include "flow.hpp"
#include "map_screen.hpp"
#include "shop.hpp"
#include "hud.hpp"
#include "input.hpp"
#include "objects.hpp"
#include "player.hpp"
#include "render.hpp"
#include "replay.hpp"

namespace {

using OutputFile=pinkie::AtomicFile;


std::string asset_dir() {
    if (const char* env = std::getenv("PINKIE_ASSETS")) return env;
    auto candidates=pinkie::import::imported_asset_paths(pinkie::import::user_data_root());
    if (const char* base = SDL_GetBasePath())
        candidates.push_back(pinkie::utf8_path(base) / PINKIE_RELATIVE_ASSETS);
    if(auto data=pinkie::environment_path("XDG_DATA_HOME");!data.empty())candidates.push_back(data/"pinkie/assets/s1");
#ifndef _WIN32
    else if(auto home=pinkie::environment_path("HOME");!home.empty())candidates.push_back(home/".local/share/pinkie/assets/s1");
#endif
    candidates.push_back(pinkie::utf8_path(PINKIE_INSTALLED_ASSETS));
#ifdef _WIN32
    candidates.push_back(pinkie::import::user_data_root()/"assets/s1");
#endif
    if (std::strlen(PINKIE_DEFAULT_ASSETS)) candidates.push_back(pinkie::utf8_path(PINKIE_DEFAULT_ASSETS));
    for (const auto& candidate : candidates) {
        std::error_code error;
        if (std::filesystem::is_regular_file(candidate / "levels.bin", error))
            return pinkie::path_utf8(candidate.lexically_normal());
    }
    if (!candidates.empty()) return pinkie::path_utf8(candidates.front().lexically_normal());
    return PINKIE_DEFAULT_ASSETS;
}


}  // namespace

int main(int argc, char** argv) {
    std::string export_save,import_save;
    std::string level_name;
    bool level_requested = false;
    std::string asset_path = asset_dir();
    bool explicit_assets = std::getenv("PINKIE_ASSETS") != nullptr;
    bool request_import=false, request_widescreen=false;
    std::vector<std::string> extra_paths;
    std::string screenshot;
    std::string trace_path;
    std::string replay_path;
    int frames = -1;
    unsigned upgrades=0;
    bool start_on_presentation=false,start_on_map=false,start_on_title=false,shop_room_controls=false,linear_campaign=false;
    bool no_audio = false,skip_intro=false,jump_upgrade=false,weapon_upgrade=false,bridge_upgrade=false,water_upgrade=false;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        auto next = [&](const char* what) -> std::string {
            if (i + 1 >= argc) {
                std::fprintf(stderr, "%s needs a value\n", what);
                std::exit(2);
            }
            return argv[++i];
        };
        if (arg == "--help" || arg == "-h") {
            std::puts("Usage: pinkie [options]\n"
                      "Start without options to show the original publisher sequence and title.\n\n"
                      "  --assets DIR         Base game data pack (s1)\n"
                      "  --extra-assets DIR   Add another data pack (repeatable)\n"
                      "  --level NAME         Start a level directly\n"
                      "  --title              Open the title screen\n"
                      "  --widescreen         Wider view in normal levels\n"
                      "  --import             Import another set of ADF disks\n"
                      "  --presentation       Show original publishers and credits\n"
                      "  --level-map          Open the section map\n"
                      "  --no-audio           Disable sound\n"
                      "  --frames N           Run N frames headless\n"
                      "  --screenshot FILE    Save a PPM image headless\n"
                      "  --replay FILE        Play recorded inputs\n"
                      "  --trace FILE         Save a JSON state trace\n"
                      "  --export-save FILE   Export saved level progress\n"
                      "  --import-save FILE   Import saved level progress\n"
                      "  --help, -h           Show this help\n"
                      "  --version            Show the port version\n\n"
                      "Data: saved imports in your user data folder, or installed share/pinkie/assets/s1.\n"
                      "PINKIE_ASSETS overrides automatic data discovery.");
            return 0;
        }
        else if (arg == "--version") {
            std::printf("Pinkie Reborn %s\n", PINKIE_VERSION);
            return 0;
        }
        else if (arg == "--export-save") export_save=next("--export-save");
        else if (arg == "--import-save") import_save=next("--import-save");
        else if (arg == "--level") {
            level_name = next("--level");
            level_requested = true;
        }
        else if (arg == "--extra-assets") extra_paths.push_back(next("--extra-assets"));
        else if (arg == "--assets") {
            asset_path = next("--assets");
            explicit_assets = true;
            if (asset_path.empty()) {
                std::fprintf(stderr, "--assets requires a directory\n");
                return 2;
            }
        }
        else if (arg == "--screenshot") screenshot = next("--screenshot");
        else if (arg == "--replay") replay_path = next("--replay");
        else if (arg == "--trace") trace_path = next("--trace");
        else if (arg == "--frames") {
            const auto value = next("--frames");
            const auto result = std::from_chars(value.data(), value.data() + value.size(), frames);
            if (result.ec != std::errc{} || result.ptr != value.data() + value.size() || frames <= 0) {
                std::fprintf(stderr, "--frames requires a positive integer\n");
                return 2;
            }
        }
        else if (arg == "--upgrades") {
            const auto value=next("--upgrades");
            const auto result=std::from_chars(value.data(),value.data()+value.size(),upgrades);
            if(result.ec!=std::errc{} || result.ptr!=value.data()+value.size() || upgrades>255){
                std::fprintf(stderr,"--upgrades requires an integer from 0 to 255\n");return 2;
            }
        }
        else if (arg == "--shop-room") shop_room_controls=true;
        else if (arg == "--level-map") start_on_map=true;
        else if (arg == "--import") request_import=true;
        else if (arg == "--widescreen") request_widescreen=true;
        else if (arg == "--title") start_on_title=true;
        else if (arg == "--presentation") start_on_presentation=true;
        else if (arg == "--linear-campaign") linear_campaign=true;
        else if (arg == "--water-upgrade") water_upgrade=true;
        else if (arg == "--bridge-upgrade") bridge_upgrade=true;
        else if (arg == "--weapon-upgrade") weapon_upgrade=true;
        else if (arg == "--jump-upgrade") jump_upgrade=true;
        else if (arg == "--skip-intro") skip_intro=true;
        else if (arg == "--no-audio") no_audio = true;
        else {
            std::fprintf(stderr, "unknown option %s\n", arg.c_str());
            return 2;
        }
    }

    if(!export_save.empty() || !import_save.empty()){
        if(!export_save.empty() && !import_save.empty()){std::fprintf(stderr,"Choose import or export\n");return 2;}
        pinkie::SaveSlots slots(pinkie::import::user_data_root());
        const auto local=slots.path();
        pinkie::SaveProgress progress;std::string message;
        const auto source=import_save.empty()?local:pinkie::utf8_path(import_save);
        const auto destination=export_save.empty()?local:pinkie::utf8_path(export_save);
        if(!pinkie::read_progress(source,progress,message) || !(export_save.empty()?slots.store(progress,message):pinkie::write_progress(destination,progress,message))){std::fprintf(stderr,"Save: %s\n",message.c_str());return 1;}
        std::puts("Spielstand uebertragen");return 0;
    }
    if(start_on_presentation && (start_on_title || start_on_map || linear_campaign || level_requested)){std::fprintf(stderr,"--presentation cannot be combined with --title, --level, --level-map or --linear-campaign\n");return 2;}
    if (start_on_map && linear_campaign) {
        std::fprintf(stderr, "--linear-campaign and --level-map cannot be combined\n");
        return 2;
    }
    if(start_on_title && (start_on_map || linear_campaign || level_requested)){std::fprintf(stderr,"--title cannot be combined with --level, --level-map or --linear-campaign\n");return 2;}

    auto same_path = [](const std::string& first, const std::string& second) {
        if (first.empty() || second.empty()) return false;
        if (first == second) return true;
        std::error_code error;
        if (std::filesystem::equivalent(pinkie::utf8_path(first), pinkie::utf8_path(second), error)) return true;
        const auto first_path = std::filesystem::weakly_canonical(pinkie::utf8_path(first), error);
        if (error) return false;
        const auto second_path = std::filesystem::weakly_canonical(pinkie::utf8_path(second), error);
        return !error && first_path == second_path;
    };
    if (same_path(trace_path, screenshot) || same_path(replay_path, trace_path) ||
        same_path(replay_path, screenshot)) {
        std::fprintf(stderr, "replay, trace and screenshot require distinct paths\n");
        return 2;
    }

    pinkie::Replay replay;
    if (!replay_path.empty()) {
        std::ifstream in(pinkie::utf8_path(replay_path));
        std::string error;
        if (!in) { std::fprintf(stderr, "replay: cannot read file\n"); return 2; }
        if (!replay.load(in, error)) {
            std::fprintf(stderr, "replay: %s\n", error.c_str());
            return 2;
        }
        if (frames < 0) frames = replay.ticks();
    }
    pinkie::Assets assets;
    std::string error;
    const bool loaded=!request_import && assets.load(pinkie::utf8_path(asset_path),error);
    if(!loaded) {
        const bool graphical=frames<0 && screenshot.empty() && replay_path.empty();
        if(graphical && (request_import || !explicit_assets)) {
            std::string wizard_error;
            const auto imported=pinkie::run_import_wizard(&wizard_error);
            if(imported.empty()) {
                if(!wizard_error.empty()) {std::fprintf(stderr,"Import window: %s\n",wizard_error.c_str());return 1;}
                return 0;
            }
            asset_path=pinkie::path_utf8(imported);explicit_assets=false;extra_paths.clear();
            if(!level_requested && !start_on_map && !start_on_presentation && !linear_campaign && !skip_intro)start_on_title=true;
            if(!assets.load(imported,error)) {std::fprintf(stderr,"Imported assets: %s\n",error.c_str());return 1;}
        } else {
            std::fprintf(stderr,"assets (%s): %s\n",asset_path.c_str(),request_import?"--import requires an interactive window":error.c_str());return 1;
        }
    }
    pinkie::Game game;
    const bool auto_packs=!explicit_assets && extra_paths.empty();
    if (auto_packs) {
        const auto parent = pinkie::utf8_path(asset_path).parent_path();
        for (int section = 2; section <= 5; ++section) {
            const auto candidate = parent / ("s" + std::to_string(section));
            std::error_code inspect_error;
            const bool exists = std::filesystem::exists(candidate / "levels.bin", inspect_error);
            if (inspect_error) {
                std::fprintf(stderr, "cannot inspect assets (%s): %s\n",
                             pinkie::path_utf8(candidate).c_str(), inspect_error.message().c_str());
                return 1;
            }
            if (exists) extra_paths.push_back(pinkie::path_utf8(candidate));
        }
    }
    if(auto_packs)for(int section=1;section<=5;++section){
        const auto boss_path=pinkie::utf8_path(asset_path).parent_path()/("boss"+std::to_string(section));
        if(std::filesystem::exists(boss_path/"levels.bin") && std::find(extra_paths.begin(),extra_paths.end(),pinkie::path_utf8(boss_path))==extra_paths.end())extra_paths.push_back(pinkie::path_utf8(boss_path));
    }
    if(auto_packs){const auto ending_path=pinkie::utf8_path(asset_path).parent_path()/"ending";if(std::filesystem::exists(ending_path/"levels.bin") && std::find(extra_paths.begin(),extra_paths.end(),pinkie::path_utf8(ending_path))==extra_paths.end())extra_paths.push_back(pinkie::path_utf8(ending_path));}
    std::vector<pinkie::Assets> extras(extra_paths.size());
    std::vector<pinkie::LevelSource> catalog;
    std::map<std::string, std::filesystem::path> names;
    size_t index = level_requested ? size_t(-1) : 0;
    auto append = [&](const pinkie::Assets& pack) {
        for (size_t i = 0; i < pack.level_count(); ++i) {
            const auto& name = pack.level_at(i)->name;
            const auto [existing, inserted] = names.emplace(name, pack.directory());
            if (!inserted) {
                std::fprintf(stderr, "duplicate level %s in %s and %s\n", name.c_str(),
                             pinkie::path_utf8(existing->second).c_str(), pinkie::path_utf8(pack.directory()).c_str());
                return false;
            }
            if (name == level_name) index = catalog.size();
            catalog.push_back({&pack, i});
        }
        return true;
    };
    if (!append(assets)) return 1;
    for (size_t i = 0; i < extras.size(); ++i) {
        if (!extras[i].load(pinkie::utf8_path(extra_paths[i]), error)) {
            std::fprintf(stderr, "assets (%s): %s\n", extra_paths[i].c_str(), error.c_str());
            return 1;
        }
        if (!append(extras[i])) return 1;
    }
    const auto mask = upgrades|(jump_upgrade?4:0)|(weapon_upgrade?2:0)|(bridge_upgrade?1:0)|(water_upgrade?128:0);
    if (!game.start_catalog(assets, std::move(catalog), index, !skip_intro, mask)) {
        std::fprintf(stderr, "level %s not found\n", level_name.c_str());
        return 1;
    }

    game.map_enabled=!linear_campaign;game.shop_room_controls=shop_room_controls;
    const bool automatic_title=!start_on_title && !start_on_presentation && !level_requested && !start_on_map && !linear_campaign && !skip_intro && replay_path.empty() && frames<0 && screenshot.empty();
    if(start_on_presentation || start_on_title || automatic_title){const bool opened=start_on_presentation ? game.open_presentation() : automatic_title ? (game.open_presentation() || game.open_title()) : game.open_title();if(!opened && (start_on_title || start_on_presentation)){std::fprintf(stderr,"requested title/presentation artwork missing from base assets\n");return 1;}if(opened)game.shop_room_controls=true;}
    if (start_on_map) {
        game.open_map();
        if (!game.map_open) {
            std::fprintf(stderr, "level %s has no map route\n", game.level_name().c_str());
            return 1;
        }
    }
    if (!screenshot.empty() && frames < 0) frames = 1;
    const bool headless = !screenshot.empty() || frames >= 0;
    if (headless) no_audio = true;
    if (headless) SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "dummy");
    if (!SDL_Init(SDL_INIT_VIDEO | (headless ? 0 : SDL_INIT_GAMEPAD))) {
        std::fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        return 1;
    }
    if (!no_audio && !SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        std::fprintf(stderr, "audio unavailable; continuing without sound: %s\n", SDL_GetError());
        no_audio = true;
    }

    pinkie::Settings settings;
    if(!headless)settings.load();
    if(request_widescreen)settings.widescreen_levels=true;
    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;
    SDL_Texture* texture = nullptr;
    if (!headless) {
        window = SDL_CreateWindow("Pinkie Reborn", settings.width,
                                  settings.height, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
        if (window == nullptr) {
            std::fprintf(stderr, "window: %s\n", SDL_GetError());
            SDL_Quit();
            return 1;
        }
        if(settings.monitor>=0){int count=0;auto* ids=SDL_GetDisplays(&count);if(settings.monitor<count)SDL_SetWindowPosition(window,SDL_WINDOWPOS_CENTERED_DISPLAY(ids[settings.monitor]),SDL_WINDOWPOS_CENTERED_DISPLAY(ids[settings.monitor]));else settings.monitor=-1;SDL_free(ids);}
        if(settings.fullscreen && !SDL_SetWindowFullscreen(window,true))settings.fullscreen=false;
        SDL_SetWindowMinimumSize(window,320,256);
#ifdef PINKIE_OPENGL
        if(!SDL_GetHint(SDL_HINT_RENDER_DRIVER))renderer=SDL_CreateRenderer(window,"opengl");
#endif
        if(!renderer)renderer = SDL_CreateRenderer(window, nullptr);
        if (renderer == nullptr) {
            std::fprintf(stderr, "renderer: %s\n", SDL_GetError());
            SDL_DestroyWindow(window);
            SDL_Quit();
            return 1;
        }
        SDL_SetRenderVSync(renderer,settings.vsync?1:0);
        texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_XRGB8888,
                                    SDL_TEXTUREACCESS_STREAMING, pinkie::kScreenW,
                                    pinkie::kScreenH);
        if (texture == nullptr) {
            std::fprintf(stderr, "texture: %s\n", SDL_GetError());
            SDL_DestroyRenderer(renderer);
            SDL_DestroyWindow(window);
            SDL_Quit();
            return 1;
        }
        SDL_SetTextureScaleMode(texture, settings.scaling==2?SDL_SCALEMODE_LINEAR:SDL_SCALEMODE_NEAREST);
    }

    OutputFile trace_output, screenshot_output;
    if (!trace_output.prepare(pinkie::utf8_path(trace_path)) || !screenshot_output.prepare(pinkie::utf8_path(screenshot))) {
        std::fprintf(stderr, "cannot prepare output files\n");
        SDL_DestroyTexture(texture);
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    std::ofstream trace;
    if (!trace_path.empty()) {
        trace.open(trace_output.path());
        if (!trace) {
            std::fprintf(stderr, "cannot write trace\n");
            SDL_DestroyTexture(texture);
            SDL_DestroyRenderer(renderer);
            SDL_DestroyWindow(window);
            SDL_Quit();
            return 1;
        }
        trace << "{\"version\":2,\"frames\":[\n";
    }

    std::unique_ptr<pinkie::Music> music;
    pinkie::SoundPreview sound_preview;
    std::string requested_audio_device=settings.audio_device;
    const pinkie::Assets* audio_pack = nullptr;
    bool audio_shop = false;
    bool audio_selection = false;
    bool audio_title=false,audio_password=false,audio_alternate=false;
    size_t audio_level = 0;
    pinkie::Renderer frame_buffer;
    pinkie::InputMap input;
    if(!headless)input.open_devices();
    std::vector<uint32_t> pixels(static_cast<size_t>(pinkie::kScreenW) * pinkie::kScreenH, 0);
    pinkie::OptionsMenu options;
    pinkie::ScreenEffects screen_effects;
    pinkie::SharpScaler sharp_scaler;
    bool effect_error_reported=false;
    bool modern_title_shown=false;
    pinkie::SaveSlots slots(pinkie::import::user_data_root());
    auto progress_path=slots.path();
    pinkie::SaveProgress saved_progress;std::string progress_error;
    auto refresh_slots=[&](){
        options.save_slot=slots.selected();progress_path=slots.path();
        options.can_continue=pinkie::read_progress(progress_path,saved_progress,progress_error);
        pinkie::SaveProgress preview;
        options.can_restore_backup=pinkie::read_progress(slots.backup_path(),preview,progress_error);
        for(int i=0;i<pinkie::SaveSlots::count;++i)options.slot_previews[i]=pinkie::read_progress(slots.path(i),preview,progress_error)?pinkie::progress_preview(preview):"Leer / kein gueltiger Spielstand";
    };
    refresh_slots();
    uint64_t last_saved_entry=0;std::optional<pinkie::SaveProgress> last_written_progress;
#ifndef __EMSCRIPTEN__
    pinkie::SaveDialog save_dialog;
#endif
    pinkie::FocusPause focus_pause;bool focus_audio_paused=false;
    int rendered = 0;
    bool running = true, runtime_ok = true;
    Uint64 deadline = SDL_GetTicksNS();
    constexpr Uint64 tick_ns = 20000000;
#ifdef __EMSCRIPTEN__
    // Yield explicitly once per tick; avoid nested Asyncify pauses inside SDL.
    SDL_SetHint(SDL_HINT_EMSCRIPTEN_ASYNCIFY,"0");
#endif
    while (running) {
        if(!headless && replay_path.empty()){
            const bool menu_title=game.state==pinkie::GameState::Title && !game.presentation.active;
            options.set_context(menu_title);
            if(!menu_title || game.title.password_open)modern_title_shown=false;
            else if(!modern_title_shown && game.title.fade==1){options.open_root(true);modern_title_shown=true;}
        }
        if(!headless){input.set_bindings(settings.bindings);input.set_gamepad_bindings(settings.pad_bindings,settings.deadzone,settings.invert_y);input.select_controller(settings.controller_guid,settings.controller_ordinal);}
        options.can_give_up=!game.map_open && !game.ending.active && !game.presentation.active && !game.demo_active && (game.state==pinkie::GameState::Playing || game.state==pinkie::GameState::Dying || game.state==pinkie::GameState::Exiting);
        if(!headless)options.tick(window);
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if(!headless && event.type==SDL_EVENT_WINDOW_RESIZED && !options.display_pending() && !(SDL_GetWindowFlags(window)&SDL_WINDOW_FULLSCREEN)){
                int width=0,height=0;SDL_GetWindowSize(window,&width,&height);settings.width=std::clamp(width,320,16384);settings.height=std::clamp(height,256,16384);
            }
            if(music && event.type==SDL_EVENT_AUDIO_DEVICE_REMOVED && !event.adevice.recording){if(!music->device_removed(event.adevice.which))std::fprintf(stderr,"audio output lost: %s\n",SDL_GetError());}
            if(music && event.type==SDL_EVENT_AUDIO_DEVICE_ADDED && !event.adevice.recording && !music->output_active())music->start();
#ifndef __EMSCRIPTEN__
            if(!headless && game.state==pinkie::GameState::Title && options.main_menu_open() && event.type==SDL_EVENT_KEY_DOWN && !event.key.repeat && (event.key.key==SDLK_F7 || event.key.key==SDLK_F8)){
                options.open_root(true);save_dialog.open(window,event.key.key==SDLK_F8);continue;
            }
#endif
            if(!headless && focus_pause.handle(event,rendered>0 && game.state!=pinkie::GameState::Title)){
                options.open_root(game.state==pinkie::GameState::Title);
                SDL_Event released{};released.type=SDL_EVENT_WINDOW_FOCUS_LOST;input.handle(released);
                if(sound_preview.active())sound_preview.stop();
            }
            if(!focus_pause.focused && ((event.type>=SDL_EVENT_KEY_DOWN && event.type<SDL_EVENT_MOUSE_MOTION) ||
               event.type==SDL_EVENT_MOUSE_BUTTON_DOWN || event.type==SDL_EVENT_MOUSE_BUTTON_UP || event.type==SDL_EVENT_MOUSE_WHEEL ||
               event.type==SDL_EVENT_GAMEPAD_BUTTON_DOWN || event.type==SDL_EVENT_GAMEPAD_BUTTON_UP || event.type==SDL_EVENT_GAMEPAD_AXIS_MOTION))continue;
            options.observe_input(event);
            const bool was_open=options.active;
            if(!headless && options.handle(event,settings,window,renderer)){
                if(was_open!=options.active){input.suppress_gamepads_until_release();SDL_Event released{};released.type=SDL_EVENT_WINDOW_FOCUS_LOST;input.handle(released);released.type=SDL_EVENT_WINDOW_FOCUS_GAINED;input.handle(released);}
            }else input.handle(event);
        }
#ifndef __EMSCRIPTEN__
        if(const auto transfer=save_dialog.take()){
            pinkie::SaveProgress progress;
            const auto source=transfer->importing?transfer->path:progress_path;
            const auto destination=transfer->importing?progress_path:transfer->path;
            const bool success=pinkie::read_progress(source,progress,progress_error) && (transfer->importing?slots.store(progress,progress_error):pinkie::write_progress(destination,progress,progress_error));
            if(success && transfer->importing){refresh_slots();last_written_progress.reset();}
            options.open_root(true);options.notify(success?"Spielstand uebertragen":"Spielstand-Uebertragung fehlgeschlagen");
        }
#endif
        if(options.quit)break;
        if(options.request!=pinkie::OptionsMenu::Request::None){
            const auto request=options.request;options.request=pinkie::OptionsMenu::Request::None;
            if(request==pinkie::OptionsMenu::Request::SelectSlot){
                const bool changed=slots.select(options.save_slot,progress_error);refresh_slots();last_written_progress.reset();
                if(!changed)options.notify("Spielplatz konnte nicht gewaehlt werden");
#ifdef __EMSCRIPTEN__
                else EM_ASM({if(Module.pinkieSave)Module.pinkieSave();});
#endif
            }
            else if(request==pinkie::OptionsMenu::Request::RestoreBackup){
                const bool restored=slots.restore_backup(progress_error);refresh_slots();last_written_progress.reset();
                options.notify(restored?"Vorheriger Spielstand wiederhergestellt":"Sicherung konnte nicht geladen werden");
#ifdef __EMSCRIPTEN__
                if(restored)EM_ASM({if(Module.pinkieSave)Module.pinkieSave();});
#endif
            }
            else if(request==pinkie::OptionsMenu::Request::ContinueSave){
                if(!pinkie::read_progress(progress_path,saved_progress,progress_error) || !game.restore_progress(saved_progress)){options.open_root(true);options.notify("Spielstand kann nicht geladen werden");}
            }
            else if(request==pinkie::OptionsMenu::Request::NewGame)game.start_from_menu();
            else if(request==pinkie::OptionsMenu::Request::Demo)game.start_from_menu(true);
            else if(request==pinkie::OptionsMenu::Request::Password)game.open_password_from_menu();
            else if(request==pinkie::OptionsMenu::Request::Title){game.open_title();modern_title_shown=false;}
            else if(request==pinkie::OptionsMenu::Request::GiveUp)game.give_up_from_menu();
            input.suppress_gamepads_until_release();
            SDL_Event released{};released.type=SDL_EVENT_WINDOW_FOCUS_LOST;input.handle(released);released.type=SDL_EVENT_WINDOW_FOCUS_GAINED;input.handle(released);
        }
        if (input.quit_requested()) break;

        if(!options.active && sound_preview.active()){sound_preview.stop();if(music)music->pause_output(false);}
        if(!headless)game.title.alternate_music=settings.alternate_music;
        const bool map_controls=game.map_open&&!game.shop_open&&!game.section_select&&!game.password_notice;
        const auto controls = replay_path.empty() ? input.state(map_controls) : replay.at(rendered);
        const auto before_tick=game.player.physics_tick;
        const bool safe_map=game.map_open && !game.shop_open && !game.password_notice && (game.section_select || game.map_cursor.handler==0x81750);
        const bool safe_entry=game.entry_revision!=last_saved_entry && game.state==pinkie::GameState::Playing && !game.map_open && !game.shop_open && !game.presentation.active;
        if(!headless && !game.demo_active && game.state!=pinkie::GameState::Title && (safe_map || safe_entry)){
            const auto checkpoint=safe_map?game.map_progress():game.entry_progress;
            if(!last_written_progress || !pinkie::same_progress_checkpoint(*last_written_progress,checkpoint)){
                if(slots.store(checkpoint,progress_error)){
                    last_written_progress=checkpoint;refresh_slots();
#ifdef __EMSCRIPTEN__
                    EM_ASM({if(Module.pinkieSave)Module.pinkieSave();});
#endif
                }else{last_written_progress=checkpoint;options.open_root(false);options.notify("Spielstand konnte nicht gespeichert werden");}
            }
            last_saved_entry=game.entry_revision;
        }
        if(!headless && !focus_pause.focused && rendered>0 && game.state!=pinkie::GameState::Title && !focus_pause.active){focus_pause.active=true;options.open_root(false);}
        focus_pause.resume(!options.active);
        if(!options.active && !focus_pause.active)game.tick(controls);
        if(music && !sound_preview.active()){
            if(focus_pause.active){music->pause_output(true);focus_audio_paused=true;}
            else if(focus_audio_paused){music->pause_output(false);focus_audio_paused=false;}
        }
        if(!no_audio){
            const bool stage_ended=game.presentation.active || game.password_notice || (game.ending.active && game.ending_message>=0 && game.ending_message<3) || (game.map_open ? game.campaign.finished() : (game.state==pinkie::GameState::LevelComplete || game.state==pinkie::GameState::PackComplete || game.state==pinkie::GameState::GameOver));
            const bool title_screen=game.state==pinkie::GameState::Title;
            const auto* pack = stage_ended ? nullptr : (game.map_open || title_screen || game.ending.active) ? &assets : game.assets;
            if (audio_pack != pack || audio_shop != game.shop_open ||
                audio_selection != game.section_select ||
                audio_title!=title_screen || ((!title_screen || game.title.password_open) && audio_alternate!=game.title.alternate_music) ||
                audio_password!=(title_screen && game.title.password_open) ||
                (pack && !game.shop_open && audio_level != game.level_index)) {
                music.reset();
                audio_pack = pack;
                audio_shop = game.shop_open;
                audio_selection = game.section_select;
                audio_title=title_screen;audio_alternate=game.title.alternate_music;
                audio_password=title_screen && game.title.password_open;
                audio_level = game.level_index;
                if (pack) {
                    music = std::make_unique<pinkie::Music>();
                    requested_audio_device=settings.audio_device;
                    const auto dir = pack->directory();
                    auto module = dir / "LEVEL.MOD";
                    std::error_code ec;
                    if (pack == &assets && !std::filesystem::is_regular_file(module, ec))
                        module = dir / "WORLD1.MOD";
                    if (audio_shop && std::filesystem::is_regular_file(dir / "SHOP.MOD", ec))
                        module = dir / "SHOP.MOD";
                    if(game.map_open)module=dir/(game.shop_open || game.section_select?"SHOP.MOD":"SELECT.MOD");
                    const auto mode=game.title.alternate_music?"1":"0";
                    std::filesystem::path original_module;
                    if(title_screen)original_module=audio_password?assets.directory()/"music"/(std::string("shop-")+mode+".MOD"):assets.directory()/"music/title.MOD";
                    else if(game.map_open || game.ending.active)original_module=assets.directory()/"music"/(std::string(game.map_open && !game.shop_open && !game.section_select?"map-":"shop-")+mode+".MOD");
                    else if(const auto route=pinkie::stage_route(game.level_name()))original_module=assets.directory()/"music"/(std::string(game.boss()?"boss-":"level-")+mode+"-"+std::to_string(route->section)+".MOD");
                    if(!original_module.empty() && std::filesystem::is_regular_file(original_module,ec))module=original_module;
                    if (std::filesystem::exists(module, ec) &&
                        !music->load(pinkie::path_utf8(module), error))
                        std::fprintf(stderr, "music: %s\n", error.c_str());
                    const auto effects = dir / "sfx.bin";
                    const bool has_effects = std::filesystem::exists(effects, ec);
                    const bool loaded_effects = has_effects && music->load_effects(pinkie::path_utf8(effects), error);
                    if (has_effects && !loaded_effects) std::fprintf(stderr, "effects: %s\n", error.c_str());
                    if ((music->loaded() || loaded_effects) && !music->start(settings.audio_device))
                        std::fprintf(stderr, "audio: %s\n", SDL_GetError());
                }
            }
            if (music && !sound_preview.active()) music->effect_tick(!options.active && (game.player.physics_tick!=before_tick || game.state==pinkie::GameState::Title || game.map_open) && game.player.sound_event ? game.player.sound_event : 1);
        }
        const auto viewport=pinkie::render_viewport_for(game,settings.widescreen_levels);
        if(frame_buffer.width()!=viewport.width){
            if(!headless && !pinkie::replace_screen_texture(renderer,texture,viewport.width,pinkie::kScreenH)){
                std::fprintf(stderr,"viewport texture: %s\n",SDL_GetError());runtime_ok=false;break;
            }
            frame_buffer=pinkie::Renderer(viewport.width);
        }
        frame_buffer.clear(0);
        const auto* boss=game.boss();
        if(game.ending.active)frame_buffer.draw_ending(*game.assets,game.ending,game.player);
        else if(boss)frame_buffer.draw_boss(*game.assets,*boss,game.player);
        else frame_buffer.draw_level(*game.assets, *game.level, viewport.camera.hs, viewport.camera.vs, game.player.physics_tick, game.assets == &assets);
        if(!game.ending.active){frame_buffer.draw_portal(*game.assets,game.objects.portal(),viewport.camera.hs,viewport.camera.vs);
        frame_buffer.draw_objects(*game.assets, game.objects, viewport.camera.hs, viewport.camera.vs);}
        if(!game.ending.active && !boss)frame_buffer.draw_player(*game.assets, game.player, viewport.camera.hs, viewport.camera.vs);
        if(!game.ending.active){frame_buffer.draw_eggs(*game.assets, game.objects, viewport.camera.hs, viewport.camera.vs);
        frame_buffer.draw_idle(*game.assets,game.objects.idle_overlay(),viewport.camera.hs,viewport.camera.vs);}
        pinkie::draw_hud(frame_buffer, game.hud,viewport.hud_offset);

        if (trace.is_open()) {
            int boss_hits=boss?boss->completed:0;
            if(game.boss1.active){boss_hits=0;for(int i=13;i<17;++i)boss_hits+=game.boss1.actors[i].hits;}
            // Final totem contact clears one of the three head bytes before completed is sampled.
            if(game.boss3.active && game.boss3.stage==3 && game.boss3.motion.phase==0x6e2ea)boss_hits=36;
            trace << (rendered == 0 ? "" : ",\n") << "{\"tick\":" << rendered
                  << ",\"f\":" << game.frame << ",\"x\":" << (game.player.x >> 16)
                  << ",\"x_fp\":" << game.player.x << ",\"y_fp\":" << game.player.y
                  << ",\"y\":" << (game.player.y >> 16) << ",\"vx\":" << game.player.vx
                  << ",\"vy\":" << game.player.vy << ",\"grounded\":"
                  << (game.player.grounded ? "true" : "false") << ",\"lives\":" << game.player.lives
                  << ",\"level\":" << std::quoted(game.level_name())
                  << ",\"state\":" << std::quoted(pinkie::state_name(game.state))
                  << ",\"paused\":" << (game.paused ? "true" : "false")
                  << ",\"fading\":" << (game.fading ? "true" : "false")
                  << ",\"map_open\":" << (game.map_open ? "true" : "false")
                  << ",\"section_select\":" << (game.section_select ? "true" : "false")
                  << ",\"selected_section\":" << game.selected_section
                  << ",\"completed_sections\":" << unsigned(game.campaign.completed_sections)
                  << ",\"ending_active\":" << (game.ending.active?"true":"false")
                  << ",\"ending_message\":" << game.ending_message
                  << ",\"ending_phase\":" << game.ending.vehicle_phase
                  << ",\"title_choice\":" << game.title.choice
                  << ",\"title_password\":" << (game.title.password_open?"true":"false")
                  << ",\"password_notice\":" << (game.password_notice?"true":"false")
                  << ",\"music_alternate\":" << (game.title.alternate_music?"true":"false")
                  << ",\"demo_active\":" << (game.demo_active?"true":"false")
                  << ",\"boss_active\":" << (boss ? "true" : "false")
                  << ",\"boss_clock\":" << (boss?boss->clock:0)
                  << ",\"boss_phase\":" << (boss?boss->motion.phase:0)
                  << ",\"boss_parts\":" << (boss?boss->completed:0)
                  << ",\"boss_hits\":" << boss_hits
                  << ",\"boss_shake_remaining\":" << (boss?boss->camera_shake.remaining:0)
                  << ",\"boss_shake_offset\":" << (boss?boss->camera_shake.offset:0)
                  << ",\"boss_background_camera\":[" << (boss?boss->background_camera.hs:0) << ',' << (boss?boss->background_camera.vs:0) << ']'
                  << ",\"map_node\":" << game.map_cursor.node
                  << ",\"map_reveal\":" << game.map_view.opening_node
                  << ",\"map_clock\":" << game.map_view.clock
                  << ",\"map_boarding\":" << game.map_view.boarding_index
                  << ",\"map_flag_falling\":" << (game.map_view.flag.falling?"true":"false")
                  << ",\"map_retry\":" << (game.map_retry?"true":"false")
                  << ",\"map_pending_level\":" << game.map_pending_level
                  << ",\"money\":" << game.player.money
                  << ",\"shop_open\":" << (game.shop_open ? "true" : "false")
                  << ",\"shop_physical\":" << (game.shop_physical ? "true" : "false")
                  << ",\"shop_actors\":" << game.shop_room_state.effects.count
                  << ",\"shop_animation\":" << game.shop_room_state.effects.animation_tick
                  << ",\"shop_entry\":" << (game.shop_room_state.entry.active?"true":"false")
                  << ",\"shop_entry_player\":" << game.shop_room_state.entry.player_handler
                  << ",\"shop_car_handler\":" << game.shop_room_state.exit.vehicle.handler
                  << ",\"shop_exit\":" << game.shop_room_state.exit.handler
                  << ",\"shop_exit_timer\":" << game.shop_room_state.exit.timeout
                  << ",\"shop_car_x\":" << game.shop_room_state.exit.vehicle.x
                  << ",\"shop_x\":" << game.shop_room_state.actor.x
                  << ",\"shop_y\":" << game.shop_room_state.actor.y
                  << ",\"shop_selection\":" << game.shop_selection
                  << ",\"map_on_foot\":" << (game.map_on_foot ? "true" : "false")
                  << ",\"player_mode\":" << std::quoted(pinkie::player_mode_name(game.player.mode))
                  << ",\"animation_tick\":" << game.player.physics_tick
                  << ",\"water_air\":" << game.player.water_air
                  << ",\"death_timer\":" << game.player.death_timer
                  << ",\"sound_event\":" << game.player.sound_event
                  << ",\"physics_flags\":" << game.player.flags
                  << ",\"jump_ticks\":" << game.player.jump_ticks
                  << ",\"camera_target\":[" << pinkie::view_target(game.objects.vehicle(),game.player).first << ',' << pinkie::view_target(game.objects.vehicle(),game.player).second << ']'
                  << ",\"random_cursor\":" << game.objects.random_state().cursor
                  << ",\"random_value\":" << static_cast<int>(game.objects.random_state().value)
                  << ",\"vehicle_handler\":" << game.objects.vehicle().handler
                  << ",\"score\":" << game.player.score
                  << ",\"delivered_eggs\":" << game.objects.collected()
                  << ",\"remaining_eggs\":" << static_cast<int>(game.objects.vehicle().remaining_mask)
                  << ",\"exit_timer\":" << game.objects.exit_timer()
                  << ",\"carrying_egg\":" << ((game.player.flags & 8) ? "true" : "false")
                  << ",\"player_frame\":" << game.player.frame_address
                  << ",\"camera\":[" << game.camera.hs << ',' << game.camera.vs << ']'
                  << ",\"display_palette\":[";
            for(size_t i=0;i<32;++i)trace << (i?",":"") << game.display.level[i];
            trace << "],\"hud_palette\":[";
            for(size_t i=0;i<16;++i)trace << (i?",":"") << game.display.hud[i];
            trace << "],\"hud_buffer\":\"" << std::hex << std::setfill('0');
            for(const auto byte:game.hud.buffer)trace << std::setw(2) << static_cast<unsigned>(byte);
            trace << std::dec << "\"" << ",\"original_input\":" << pinkie::original_input_word(controls)
                  << ",\"vehicle_charge\":" << game.objects.vehicle().charge
                  << ",\"vehicle_upgrades\":" << game.objects.vehicle().upgrades
                  << ",\"vehicle_weapon_handler\":" << game.objects.vehicle().flap_handler
                  << ",\"vehicle_weapon_index\":" << game.objects.vehicle().weapon_index
                  << ",\"checkpoint\":[" << game.objects.checkpoint().captured << ',' << game.objects.checkpoint().x << ','
                  << game.objects.checkpoint().y << ',' << game.objects.checkpoint().level << ',' << game.objects.checkpoint().handler << ']'
                  << ",\"deaths\":" << game.deaths
                  << ",\"input\":" << (controls.left | (controls.right << 1) | (controls.jump << 2) |
                      (controls.fire << 3) | (controls.confirm << 4) | (controls.restart << 5) | (controls.pause << 6) | (controls.down << 7) | (controls.map_toggle << 8) | (controls.shop << 9))
                  << ",\"objects\":[";
            bool first = true;
            auto record = [&](const pinkie::GameObject& obj) {
                if (!obj.active || !obj.visible) return;
                trace << (first ? "" : ",") << "{\"x\":" << obj.x << ",\"y\":" << obj.y
                      << ",\"type\":" << static_cast<int>(obj.type)
                      << ",\"frame\":" << obj.frame;
                if (obj.type == 2) trace << ",\"egg_handler\":" << obj.egg.handler << ",\"egg_flags\":" << obj.egg.flags;
                trace << "}";
                first = false;
            };
            for(const auto& actor:game.objects.portal().actors)if(actor.frame!=0x6eca6) {
                pinkie::GameObject part;part.frame=actor.frame;part.x=actor.x>>16;
                part.y=(actor.y>>16)+(actor.frame==0x6f5e2?game.objects.portal().frame_shift:0);record(part);
            }
            if(game.objects.pooled()){for(const auto& obj:game.objects.pooled_draw())record(obj);for(const auto& obj:game.objects.objects())if(obj.type==2)record(obj);}else {
            for (const auto& obj : game.objects.objects()) record(obj);
            for (const auto& part : game.objects.actor_parts()) record(part);
            for(const auto& s:game.objects.walker_shots())if(s.active){pinkie::GameObject shot;shot.frame=static_cast<int>(s.frame);shot.x=s.x>>16;shot.y=s.y>>16;shot.visible=s.flags&0x80000000;record(shot);}
            for(const auto& p:game.objects.hazard_particles())if(p.active){pinkie::GameObject part;part.frame=0x701d4;part.x=p.x>>16;part.y=p.y>>16;record(part);}
            for (const auto& child : game.objects.children()) record(child);
            for(const auto& fragment:game.objects.fragments())if(fragment.active) {
                pinkie::GameObject shell;shell.frame=0x6fbfc;shell.x=fragment.x>>16;shell.y=fragment.y>>16;record(shell);
            }
            }
            for (const auto& part : game.objects.vehicle_parts()) record(part);
            trace << "],\"idle_overlay\":[";
            const auto& eye=game.objects.idle_overlay();
            if(eye.active())trace << "{\"x\":" << (eye.x>>16) << ",\"y\":" << (eye.y>>16)
                << ",\"dx\":" << eye.dx << ",\"dy\":" << eye.dy << ",\"frame\":" << eye.frame << "}";
            trace << "]}";
        }

        if (!headless) {
            if(game.presentation.active)game.presentation.draw(assets,pixels);
            else if(game.password_notice)game.title.draw_notice(*game.base_assets->title_artwork(),game.campaign.completed_sections,pixels);
            else if(game.state==pinkie::GameState::Title)game.title.draw(*game.base_assets->title_artwork(),pixels);
            else if(game.ending.active && game.ending_message>=0)pinkie::draw_ending_message(game,pixels);
            else if(game.map_open)pinkie::draw_map_screen(game,pixels,settings.collection_overview);
            else pinkie::convert_display(frame_buffer, game.display, pixels);
            SDL_SetTextureScaleMode(texture,settings.scaling==2?SDL_SCALEMODE_LINEAR:SDL_SCALEMODE_NEAREST);
            SDL_UpdateTexture(texture, nullptr, pixels.data(),
                              frame_buffer.width() * static_cast<int>(sizeof(uint32_t)));
            int output_w=0,output_h=0;
            SDL_GetRenderOutputSize(renderer,&output_w,&output_h);
            const float ratio=frame_buffer.width()!=pinkie::kScreenW?16.0f/9.0f:settings.aspect==1?4.0f/3.0f:320.0f/256.0f;
            float height=std::min(float(output_h),float(output_w)/ratio);
            if(settings.scaling==0 && height>=256)height=std::max(1.0f,std::floor(height/256))*256;
            const float width=height*ratio;
            SDL_FRect destination{(output_w-width)/2,(output_h-height)/2,width,height};
            SDL_SetRenderDrawColor(renderer,settings.aspect==2?18:0,settings.aspect==2?12:0,settings.aspect==2?30:0,255);
            SDL_RenderClear(renderer);
            if(settings.scaling!=1 || !sharp_scaler.draw(renderer,texture,destination))SDL_RenderTexture(renderer, texture, nullptr, &destination);
            if(!screen_effects.draw(renderer,destination,settings.screen_effect,settings.effect_strength) && !effect_error_reported){std::fprintf(stderr,"display effect unavailable: %s\n",SDL_GetError());effect_error_reported=true;}
            options.selected_controller_id=input.selected_controller_id();
            options.effect_backend=screen_effects.backend();
            options.update_control_help(game,settings);
            options.draw(renderer,settings);
            SDL_RenderPresent(renderer);
            if(music && requested_audio_device!=settings.audio_device){
                if(!music->start(settings.audio_device))std::fprintf(stderr,"audio device change failed: %s\n",SDL_GetError());
                requested_audio_device=settings.audio_device;
            }
            options.audio_output=music?(music->output_active()?music->output_name()+(music->output_fallback()?" (Standard-Fallback)":""):"Keine Audioausgabe"):"Keine aktive Wiedergabe";
            if(options.request_sound_test){
                options.request_sound_test=false;
                sound_preview.stop();if(music)music->pause_output(false);
                if(no_audio || !sound_preview.start(assets.directory(),settings,error))options.notify("Klangtest: Audio nicht verfuegbar");
                else options.notify("Klangtest: Musik, dann Originaleffekt (1 Sekunde)");
            }
            if(sound_preview.active()){
                if(music)music->pause_output(true);
                sound_preview.tick(settings);
                if(!sound_preview.active()){if(music)music->pause_output(false);options.notify("Klangtest abgeschlossen");}
            }else if(music && !focus_pause.active){music->set_sound_profile(settings.sound_profile,settings.stereo_width);music->set_volumes(settings.master_volume,settings.music_volume,settings.effect_volume,settings.muted);music->pump(882);}
            std::string title = "Pinkie Reborn — " + game.level_name() + " — Eier: " + std::to_string(game.objects.collected()) + "/3 — Punkte: " + std::to_string(game.player.score);
            if(game.ending.active)title="Pinkie Reborn — Schlusssequenz";
            if(game.state==pinkie::GameState::Title)title=game.presentation.active?"Pinkie Reborn — Originalvorspann":"Pinkie Reborn — Hoch/Runter waehlt, Feuer/Enter bestaetigt";
            if(game.map_open)title="Pinkie Reborn — Karte — Knoten "+std::to_string(game.map_cursor.node)+" — "+std::string(game.map_on_foot?"zu Fuß":"Fahrzeug")+" — Tab wechselt, Enter startet";
            if(game.section_select)title=game.campaign.finished()?"Pinkie Reborn — Alle Abschnitte gerettet — R startet neu":"Pinkie Reborn — Abschnittsauswahl — Links/Rechts wählt, Enter startet";
            if(game.password_notice)title="Pinkie Reborn — Passwort — Feuer/Enter weiter";
            if(game.shop_open){
                const auto& item=pinkie::shop_items[game.shop_selection];
                const bool owned=game.shop_sold[game.shop_selection] || (item.upgrade && (game.player.upgrades&item.upgrade));
                title="Pinkie Reborn — Shop — "+std::string(item.name)+" — Preis "+std::to_string(item.price)+" — Guthaben "+std::to_string(game.player.money)+(owned?" — gekauft":static_cast<int32_t>(game.player.money)<static_cast<int32_t>(item.price)?" — zu wenig Guthaben":"")+(game.shop_physical?" — Pfeile laufen, Hoch/Space springen, Tab Menü, S zurück":" — Hoch/Runter, Enter kauft, Tab Raum, S zurück");
            }
            if(game.presentation.active)title=game.presentation.last_life?"Pinkie Reborn — YOU HAVE FAILED":game.presentation.reaction?"Pinkie Reborn — Zwischenszene":"Pinkie Reborn — Originalvorspann";
            if (game.paused) title += " — Pause (P)";
            else if (game.state == pinkie::GameState::LevelComplete) title += game.fading ? " — Übergang" : " — Enter: weiter";
            else if (game.state == pinkie::GameState::Exiting) title += " — Ausgang";
            else if (game.state == pinkie::GameState::Dying) title += " — Leben verloren";
            else if (game.state == pinkie::GameState::GameOver) title += " — Game Over (R: Neustart)";
            else if (game.state == pinkie::GameState::PackComplete) title += game.ending.active?" — Spiel abgeschlossen (R: Neustart)":" — Pack beendet (R: Neustart)";
            else if (game.state!=pinkie::GameState::Title && !game.ending.active && game.player.mode == pinkie::PlayerMode::Vehicle) title += " — Hoch + Feuer: aussteigen";
            else if (game.state!=pinkie::GameState::Title && (game.player.flags & 4)) title += " — Luft: " + std::to_string((game.player.water_air + 24) / 25) + "s";
            SDL_SetWindowTitle(window, title.c_str());
            deadline += tick_ns;
            const Uint64 now = SDL_GetTicksNS();
#ifdef __EMSCRIPTEN__
            emscripten_sleep(now < deadline ? unsigned((deadline-now+999999)/1000000) : 0);
#else
            if (now < deadline) SDL_DelayNS(deadline - now);
#endif
            if (now > deadline && now - deadline > 250000000) deadline = now;
        }
        ++rendered;
        if (frames >= 0 && rendered >= frames) break;
    }

    bool output_ok = runtime_ok;
    if (!screenshot.empty()) {
        if(game.presentation.active)game.presentation.draw(assets,pixels);
        else if(game.password_notice)game.title.draw_notice(*game.base_assets->title_artwork(),game.campaign.completed_sections,pixels);
        else if(game.state==pinkie::GameState::Title)game.title.draw(*game.base_assets->title_artwork(),pixels);
        else if(game.ending.active && game.ending_message>=0)pinkie::draw_ending_message(game,pixels);
        else if(game.map_open)pinkie::draw_map_screen(game,pixels,settings.collection_overview);
        else pinkie::convert_display(frame_buffer, game.display, pixels);
        std::ofstream out(screenshot_output.path(), std::ios::binary);
        out << "P6\n" << frame_buffer.width() << ' ' << pinkie::kScreenH << "\n255\n";
        for (uint32_t p : pixels) {
            const char bytes[3] = {static_cast<char>(p >> 16), static_cast<char>(p >> 8), static_cast<char>(p)};
            out.write(bytes, 3);
        }
        out.close();
        if (!out) { std::fprintf(stderr, "cannot write screenshot\n"); output_ok = false; }
    }
    if (trace.is_open()) {
        trace << "\n]}\n";
        trace.close();
        if (!trace) { std::fprintf(stderr, "cannot complete trace\n"); output_ok = false; }
    }

    if (output_ok && (!trace_output.commit() || !screenshot_output.commit())) {
        std::fprintf(stderr, "cannot publish output files\n");
        output_ok = false;
    }
    sharp_scaler.reset();
    options.reset_graphics();
    screen_effects.reset();
    sound_preview.stop();
    music.reset();
    input.close_devices();
    if (texture != nullptr) SDL_DestroyTexture(texture);
    if (renderer != nullptr) SDL_DestroyRenderer(renderer);
    if (window != nullptr) SDL_DestroyWindow(window);
    SDL_Quit();
    return output_ok ? 0 : 1;
}
