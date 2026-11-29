#include "import_wizard.hpp"
#define SDL_MAIN_HANDLED
#include <SDL3/SDL_main.h>
#include <SDL3/SDL.h>
#include <atomic>
#include <iostream>
#include <thread>
#include <vector>
int main(int argc,char** argv) {
    const bool cancel=argc==2 && std::string(argv[1])=="--cancel";
    if(!cancel && argc!=4 && argc!=7) {std::cerr<<"Pass --cancel, three private ADFs, or bad + good triples for retry\n";return 2;}
    SDL_SetMainReady();
    std::atomic<bool> finished=false;
    auto key=[](SDL_Keycode code) {SDL_Event event{};event.type=SDL_EVENT_KEY_DOWN;event.key.key=code;SDL_PushEvent(&event);};
    auto drop=[&](int start) {for(int i=0;i<3;++i) {SDL_Event event{};event.type=SDL_EVENT_DROP_FILE;event.drop.data=argv[start+i];SDL_PushEvent(&event);}};
    std::thread driver([&] {
        for(int i=0;i<100 && !SDL_WasInit(SDL_INIT_VIDEO);++i)SDL_Delay(20);
        SDL_Delay(400);
        if(cancel) {key(SDLK_ESCAPE);return;}
        drop(1);key(SDLK_TAB);key(SDLK_RETURN);
        if(argc==7) {
            SDL_Delay(1500);key(SDLK_TAB);key(SDLK_RETURN);drop(4);key(SDLK_LEFT);key(SDLK_RETURN);
        }
        for(int i=0;i<400 && !finished;++i)SDL_Delay(25);
        if(!finished) {SDL_Event event{};event.type=SDL_EVENT_QUIT;SDL_PushEvent(&event);}
    });
    std::string error;
    const auto result=pinkie::run_import_wizard(&error);finished=true;driver.join();
    if(!error.empty()) {std::cerr<<error<<'\n';return 1;}
    if(cancel) {if(!result.empty())return 1;std::cout<<"Wizard cancellation passed\n";return 0;}
    if(result.empty() || !std::filesystem::exists(result/"title.bin"))return 1;
    std::cout<<result.string()<<'\n';return 0;
}
