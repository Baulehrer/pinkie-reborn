#include "save_slots.hpp"
#include "control_help.hpp"
#include "map_screen.hpp"
#include <chrono>
#include <stdexcept>
int main(){
    using namespace pinkie;
    auto check=[](bool value){if(!value)throw std::runtime_error("adventure comfort regression");};
    const auto root=std::filesystem::temp_directory_path()/("pinkie-slots-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    SaveSlots slots(root);std::string error;SaveProgress first;first.campaign.reset();first.level="S1L01";first.score=100;
    check(write_progress(root/"progress.pinkiesave",first,error));
    SaveProgress read;check(slots.selected()==0 && read_progress(slots.path(),read,error) && read.score==100);
    auto second=first;second.score=200;check(slots.store(second,error));
    check(read_progress(slots.backup_path(),read,error) && read.score==100);
    check(slots.restore_backup(error) && read_progress(slots.path(),read,error) && read.score==100);
    check(read_progress(slots.backup_path(),read,error) && read.score==200);
    check(slots.select(1,error) && slots.store(second,error));check(!std::filesystem::exists(slots.backup_path()));
    check(SaveSlots(root).selected()==1);check(!slots.select(3,error) && slots.selected()==1);
    auto invalid=second;invalid.level="../invalid";check(!slots.store(invalid,error));
    check(read_progress(slots.path(),read,error) && read.score==200);
    check(slots.select(2,error) && slots.store(first,error));
    std::filesystem::create_directory(slots.backup_path());check(!slots.store(second,error));
    check(read_progress(slots.path(),read,error) && read.score==100);std::filesystem::remove(slots.backup_path());
    {std::ofstream broken(slots.backup_path());broken<<"damaged";}
    check(!slots.restore_backup(error) && read_progress(slots.path(),read,error) && read.score==100);
    for(int slot=0;slot<3;++slot)check(read_progress(slots.path(slot),read,error) && read.score==(slot==1?200:100));
    check(rescued_eggs(first.campaign)==0);
    auto route=stage_route("S3L01");first.campaign.store_remaining(route->section,route->node,2);
    check(rescued_eggs(first.campaign)==2 && rescued_eggs(first.campaign,2)==2 && rescued_eggs(first.campaign,0)==0);
    check(progress_preview(first).find("2/150")!=std::string::npos);
    Game game;Settings settings;settings.bindings[size_t(Action::Jump)]={SDLK_J,0};
    auto help=control_help(game,settings,false,SDL_GAMEPAD_TYPE_STANDARD);
    check(help.context=="Zu Fuss" && help.lines[2].find("J")!=std::string::npos);
    game.player.mode=PlayerMode::Vehicle;help=control_help(game,settings,false,SDL_GAMEPAD_TYPE_STANDARD);
    check(help.context=="Im Fahrzeug" && help.lines[2].find("Aussteigen")!=std::string::npos);
    game.player.mode=PlayerMode::Current;check(control_help(game,settings,false,SDL_GAMEPAD_TYPE_STANDARD).context=="Im Wasser");
    settings.pad_bindings[size_t(Action::Fire)]={SDL_GAMEPAD_BUTTON_NORTH,-1};
    help=control_help(game,settings,true,SDL_GAMEPAD_TYPE_PS5);check(help.lines[3].find("Dreieck")!=std::string::npos && help.lines[0].find("Stick")!=std::string::npos);
    game.map_open=true;help=control_help(game,settings,false,SDL_GAMEPAD_TYPE_STANDARD);check(help.context=="Weltkarte" && help.lines[4].find("Ein-/Aussteigen")!=std::string::npos);
    Assets assets;game.assets=&assets;game.section_select=true;game.selected_section=2;game.campaign=first.campaign;
    const auto campaign_before=game.campaign.eggs;
    std::vector<uint32_t> original,overlay;draw_map_screen(game,original);draw_map_screen(game,overlay,true);
    check(original.size()==320*256 && original!=overlay);
    check(game.campaign.eggs==campaign_before);
    draw_map_screen(game,overlay);check(original==overlay);
    std::filesystem::remove_all(root);
}
