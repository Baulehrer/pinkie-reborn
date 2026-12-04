#include "assets.hpp"
#include "save_slots.hpp"
#include "import/user_imports.hpp"
#include "import_wizard.hpp"
#include <emscripten.h>

namespace {
std::string import_error;
}

extern "C" {
EMSCRIPTEN_KEEPALIVE int pinkie_web_save_slot(int slot){
    pinkie::SaveSlots slots(pinkie::import::user_data_root());
    if(slot>=0 && !slots.select(slot,import_error))return -1;
    return slots.selected();
}
EMSCRIPTEN_KEEPALIVE const char* pinkie_web_save_path(){
    static std::string path;path=pinkie::SaveSlots(pinkie::import::user_data_root()).path().string();return path.c_str();
}

EMSCRIPTEN_KEEPALIVE const char* pinkie_web_import_save(){
    pinkie::SaveProgress progress;
    if(pinkie::read_progress("/incoming/progress.pinkiesave",progress,import_error) &&
       pinkie::SaveSlots(pinkie::import::user_data_root()).store(progress,import_error))return "";
    return import_error.c_str();
}
EMSCRIPTEN_KEEPALIVE int pinkie_web_ready() {
    for(const auto& path:pinkie::import::imported_asset_paths(pinkie::import::user_data_root())) {
        pinkie::Assets assets;std::string error;
        if(assets.load(path,error))return 1;
    }
    return 0;
}
EMSCRIPTEN_KEEPALIVE const char* pinkie_web_import() {
    try {
        const auto destination=pinkie::import::new_import_destination(pinkie::import::user_data_root());
        if(pinkie::import::import_adf_paths({"/incoming/0.adf","/incoming/1.adf","/incoming/2.adf"},destination,import_error))return "";
    } catch(const std::exception& error) {import_error=error.what();}
    return import_error.c_str();
}
}

namespace pinkie {
std::filesystem::path run_import_wizard(std::string* error) {
    if(error)*error="Select your three ADF files on the browser page, then start the game.";
    return {};
}
}
