// Pinkie Reborn - native Amiga game port.
//
//   pinkie-reborn                               start menu; disks are loaded there
//   pinkie-reborn --level S1L03                 start at another level
//   pinkie-reborn --screenshot out.ppm          render one frame headless and exit
//   pinkie-reborn --frames 300 --trace out.txt  run headless, log positions
#include "app.hpp"
#include "headless.hpp"
#include "import/user_imports.hpp"
#include "platform_paths.hpp"
#include "save_slots.hpp"

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <charconv>
#include <cstdio>
#include <fstream>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

constexpr const char* kUsage=
    "Usage: pinkie-reborn [options] [DISK.adf...]\n"
    "Without options the start menu opens. Disk images are imported first.\n\n"
    "  --data DIR           Folder for imports, saved games and settings\n"
    "  --assets DIR         Base game data pack (s1)\n"
    "  --extra-assets DIR   Add another data pack (repeatable)\n"
    "  --level NAME         Start a level directly\n"
    "  --title              Open the original title screen\n"
    "  --presentation       Show original publishers and credits\n"
    "  --level-map          Open the section map\n"
    "  --widescreen         Wider view in normal levels\n"
    "  --no-audio           Disable sound\n"
    "  --frames N           Run N frames headless\n"
    "  --screenshot FILE    Save a PPM image headless\n"
    "  --replay FILE        Play recorded inputs headless\n"
    "  --trace FILE         Save a JSON state trace headless\n"
    "  --export-save FILE   Export saved level progress\n"
    "  --import-save FILE   Import saved level progress\n"
    "  --help, -h           Show this help\n"
    "  --version            Show the port version\n\n"
    "PINKIE_ASSETS overrides automatic data discovery.";

struct UsageError:std::runtime_error {using std::runtime_error::runtime_error;};

struct Options {
    pinkie::WindowOptions window;
    pinkie::Launch launch;
    bool direct=false;  // something other than the start menu was asked for
    pinkie::HeadlessRun headless;
    int frames=-1;
    std::string replay,export_save,import_save;
    bool help=false,version=false;
};

int number(const std::string& name,const std::string& value,int least,int most) {
    int result=0;
    const auto parsed=std::from_chars(value.data(),value.data()+value.size(),result);
    if(parsed.ec!=std::errc{} || parsed.ptr!=value.data()+value.size() || result<least || result>most)
        throw UsageError(name+" requires an integer from "+std::to_string(least)+" to "+std::to_string(most));
    return result;
}

bool same_path(const std::string& first,const std::string& second) {
    if(first.empty() || second.empty())return false;
    std::error_code error;
    const auto a=std::filesystem::weakly_canonical(pinkie::utf8_path(first),error);
    if(error)return first==second;
    const auto b=std::filesystem::weakly_canonical(pinkie::utf8_path(second),error);
    if(error)return first==second;
    return a==b || std::filesystem::equivalent(a,b,error);
}

Options read_options(int argc,char** argv) {
    using Where=pinkie::Launch::Where;
    Options options;
    auto& launch=options.launch;
    int places=0;
    for(int i=1;i<argc;++i) {
        const std::string name=argv[i];
        const auto value=[&]() -> std::string {
            if(i+1>=argc)throw UsageError(name+" needs a value");
            return argv[++i];
        };
        const auto place=[&](Where where) {launch.where=where;options.direct=true;++places;};
        const auto upgrade=[&](unsigned bit) {launch.upgrades|=bit;};
        if(name=="--help" || name=="-h")options.help=true;
        else if(name=="--version")options.version=true;
        else if(name=="--data")pinkie::import::set_user_data_root(pinkie::utf8_path(value()));
        else if(name=="--assets") {
            options.window.data=pinkie::utf8_path(value());
            if(options.window.data.empty())throw UsageError("--assets requires a directory");
        }
        else if(name=="--extra-assets")options.window.others.push_back(pinkie::utf8_path(value()));
        else if(name=="--level") {launch.level=value();options.direct=true;}
        else if(name=="--title")place(Where::title);
        else if(name=="--presentation")place(Where::presentation);
        else if(name=="--level-map")place(Where::map);
        else if(name=="--linear-campaign") {launch.linear=true;options.direct=true;++places;}
        else if(name=="--widescreen")options.window.wide=options.headless.wide=true;
        else if(name=="--no-audio")options.window.silent=true;
        else if(name=="--frames")options.frames=number(name,value(),1,1000000000);
        else if(name=="--screenshot")options.headless.screenshot=value();
        else if(name=="--replay")options.replay=value();
        else if(name=="--trace")options.headless.trace=value();
        else if(name=="--export-save")options.export_save=value();
        else if(name=="--import-save")options.import_save=value();
        else if(name=="--upgrades")upgrade(static_cast<unsigned>(number(name,value(),0,255)));
        else if(name=="--bridge-upgrade")upgrade(1);
        else if(name=="--weapon-upgrade")upgrade(2);
        else if(name=="--jump-upgrade")upgrade(4);
        else if(name=="--water-upgrade")upgrade(128);
        else if(name=="--shop-room")launch.shop_room=true;
        else if(name=="--skip-intro") {launch.skip_intro=true;options.direct=true;}
        else if(name.starts_with("-"))throw UsageError("unknown option "+name);
        else options.window.disks.push_back(pinkie::utf8_path(name));
    }
    if(options.direct && places==0)launch.where=Where::level;
    if(launch.linear)launch.where=Where::level;
    const bool title=launch.where==Where::title || launch.where==Where::presentation;
    if(places>1 || (title && !launch.level.empty()))
        throw UsageError("--title, --presentation, --level-map and --linear-campaign cannot be combined; the first two take no --level");
    if(same_path(options.headless.trace,options.headless.screenshot) || same_path(options.replay,options.headless.trace) ||
       same_path(options.replay,options.headless.screenshot))
        throw UsageError("replay, trace and screenshot require distinct paths");
    if(!options.export_save.empty() && !options.import_save.empty())throw UsageError("Choose import or export");
    return options;
}

int transfer_save(const Options& options) {
    using namespace pinkie;
    SaveSlots slots(import::user_data_root());
    const bool importing=!options.import_save.empty();
    SaveProgress progress;std::string error;
    if(!read_progress(importing?utf8_path(options.import_save):slots.path(),progress,error) ||
       !(importing?slots.store(progress,error):write_progress(utf8_path(options.export_save),progress,error))) {
        std::fprintf(stderr,"Save: %s\n",error.c_str());return 1;
    }
    std::puts("The saved game has been transferred");return 0;
}

int run_without_window(Options& options) {
    using namespace pinkie;
    Replay replay;std::string error;
    if(!options.replay.empty()) {
        std::ifstream in(utf8_path(options.replay));
        if(!in)throw UsageError("replay: cannot read file");
        if(!replay.load(in,error))throw UsageError("replay: "+error);
    }
    options.headless.frames=options.frames>0?options.frames:!options.replay.empty()?replay.ticks():1;
    GameData data;
    if(!data.load(options.window.data.empty()?find_game_data():options.window.data,options.window.others,
                  options.window.data.empty() && options.window.others.empty(),error))throw std::runtime_error(error);
    if(!options.direct)options.launch.where=Launch::Where::level;
    Game game;
    if(!start(game,data,options.launch,error))throw std::runtime_error(error);
    return run_headless(game,replay,options.headless);
}

}  // namespace

int main(int argc,char** argv) {
    bool window=false;
    try {
        Options options=read_options(argc,argv);
        if(options.help) {std::puts(kUsage);return 0;}
        if(options.version) {std::printf("Pinkie Reborn %s\n",PINKIE_VERSION);return 0;}
        if(!options.export_save.empty() || !options.import_save.empty())return transfer_save(options);
        if(options.frames>0 || !options.headless.screenshot.empty() || !options.headless.trace.empty() || !options.replay.empty())
            return run_without_window(options);
        window=true;
        if(options.direct)options.window.direct=options.launch;
        const int result=pinkie::run_window(options.window);
        SDL_Quit();
        return result;
    } catch(const UsageError& error) {
        std::fprintf(stderr,"%s\n",error.what());
        return 2;
    } catch(const std::exception& error) {
        std::fprintf(stderr,"%s\n",error.what());
        if(window)SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,"Pinkie Reborn",error.what(),nullptr);
        SDL_Quit();
        return 1;
    }
}
