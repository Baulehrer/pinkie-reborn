#pragma once
#include "flow.hpp"
#include "settings.hpp"
#include "controller_selection.hpp"
namespace pinkie {
struct ControlHelp {std::string context;std::array<std::string,6> lines;};
inline ControlHelp control_help(const Game& game,const Settings& settings,bool gamepad,SDL_GamepadType type){
    auto binding=[&](Action action){
        std::string text;const auto index=static_cast<size_t>(action);
        for(int slot=0;slot<2;++slot){
            std::string name;
            if(gamepad){const int b=settings.pad_bindings[index][slot];if(b>=0)name=controller_button_name(type,static_cast<SDL_GamepadButton>(b));}
            else {const auto key=settings.bindings[index][slot];if(key)name=SDL_GetKeyName(key);}
            if(!name.empty()){if(!text.empty())text+=" / ";text+=name;}
        }
        if(gamepad && (action==Action::Left || action==Action::Right || action==Action::Jump || action==Action::Down))text="Stick"+(text.empty()?std::string{}:" / "+text);
        return text.empty()?std::string("Nicht belegt"):text;
    };
    ControlHelp help;
    const bool vehicle=game.player.mode==PlayerMode::Vehicle;
    const bool water=vehicle?(game.objects.vehicle().flags&4):game.player.mode==PlayerMode::Current || game.player.mode==PlayerMode::CurrentExit || game.player.water_air<480;
    help.context=game.shop_open?"Shop":game.map_open?"Weltkarte":water?(vehicle?"Fahrzeug im Wasser":"Im Wasser"):vehicle?"Im Fahrzeug":"Zu Fuss";
    help.lines={"Links: "+binding(Action::Left),"Rechts: "+binding(Action::Right),"Springen / Hoch: "+binding(Action::Jump),"Feuer: "+binding(Action::Fire),"Runter: "+binding(Action::Down),"Pause: "+binding(Action::Pause)};
    if(game.map_open && !game.shop_open){help.lines[2]="Start / Bestaetigen: "+binding(Action::Confirm);help.lines[4]="Ein-/Aussteigen: "+binding(Action::Map);}
    else if(vehicle && !water){help.lines[2]="Aussteigen (im Stand): "+binding(Action::Jump);if(game.objects.vehicle().upgrades&4)help.lines[4]="Sprung laden, dann loslassen: "+binding(Action::Down);}
    else if(water)help.lines[2]="Aufwaerts: "+binding(Action::Jump);
    if(game.shop_open)help.lines[3]=game.shop_physical?"Auf den Kaufkorb springen: "+binding(Action::Jump):"Kaufen: "+binding(Action::Confirm);
    return help;
}
}
