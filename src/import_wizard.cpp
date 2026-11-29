#include "import_wizard.hpp"
#include "import/user_imports.hpp"
#include "menu_font.hpp"
#include <SDL3/SDL.h>
#include <memory>
#include <mutex>
#include <thread>
namespace pinkie {
namespace {
struct State {
    std::mutex mutex;
    std::vector<std::filesystem::path> files;
    std::string error;
    bool picking=false,busy=false,done=false,success=false;
    std::filesystem::path destination;
};
void SDLCALL selected(void* userdata,const char* const* files,int) {
    std::unique_ptr<std::shared_ptr<State>> owner(static_cast<std::shared_ptr<State>*>(userdata));auto state=*owner;
    std::lock_guard lock(state->mutex);state->picking=false;
    if(!files) {state->error=SDL_GetError();return;}
    if(!*files)return;
    std::vector<std::filesystem::path> paths;
    for(size_t i=0;files[i] && i<4;++i)paths.emplace_back(reinterpret_cast<const char8_t*>(files[i]));
    import::select_adfs(state->files,paths,state->files.size()==3,state->error);
}
}
std::filesystem::path run_import_wizard(std::string* error) {
    if(error)error->clear();
    if(!SDL_Init(SDL_INIT_VIDEO)) {if(error)*error=SDL_GetError();return {};}
    auto* window=SDL_CreateWindow("Pinkie Reborn — Spieldaten importieren",840,560,SDL_WINDOW_RESIZABLE|SDL_WINDOW_HIGH_PIXEL_DENSITY);
    auto* renderer=window?SDL_CreateRenderer(window,nullptr):nullptr;
    if(!renderer) {if(error)*error=SDL_GetError();if(window)SDL_DestroyWindow(window);SDL_QuitSubSystem(SDL_INIT_VIDEO);return {};}
    SDL_SetWindowMinimumSize(window,640,440);SDL_SetRenderLogicalPresentation(renderer,840,560,SDL_LOGICAL_PRESENTATION_LETTERBOX);
    auto state=std::make_shared<State>();std::thread worker;bool quit=false;int focus=0;size_t previous_selected=0;std::filesystem::path result;
    {
        MenuFont font;
        auto activate=[&](int action) {
            if(action==0) {
                {std::lock_guard lock(state->mutex);if(state->busy || state->picking)return;
                    state->picking=true;state->error.clear();}
                static const SDL_DialogFileFilter filters[]={{"Amiga-Disketten","adf;ADF"}};
                SDL_ShowOpenFileDialog(selected,new std::shared_ptr<State>(state),window,filters,1,nullptr,true);
            } else if(action==1) {
                std::lock_guard lock(state->mutex);if(state->busy || state->picking || state->files.size()!=3)return;
                if(worker.joinable())worker.join();
                state->error.clear();state->done=false;state->success=false;
                try {state->destination=import::new_import_destination(import::user_data_root());}
                catch(const std::exception& e) {state->error=e.what();return;}
                const auto files=state->files;const auto destination=state->destination;state->busy=true;
                worker=std::thread([state,files,destination] {
                    std::string error;const bool success=import::import_adf_paths(files,destination,error);
                    std::lock_guard complete(state->mutex);state->success=success;state->error=std::move(error);state->done=true;state->busy=false;
                });
            } else if(action==2) {std::lock_guard lock(state->mutex);if(!state->busy && !state->picking) {state->files.clear();state->error.clear();}}
            else quit=true;
        };
        while(!quit) {
            SDL_Event event;
            while(SDL_PollEvent(&event)) {
                if(event.type==SDL_EVENT_QUIT || event.type==SDL_EVENT_WINDOW_CLOSE_REQUESTED)quit=true;
                else if(event.type==SDL_EVENT_DROP_FILE && event.drop.data) {
                    std::lock_guard lock(state->mutex);
                    if(!state->busy && !state->picking)import::select_adfs(state->files,{std::filesystem::path(reinterpret_cast<const char8_t*>(event.drop.data))},false,state->error);
                } else if(event.type==SDL_EVENT_KEY_DOWN && !event.key.repeat) {
                    if(event.key.key==SDLK_ESCAPE)quit=true;
                    else if(event.key.key==SDLK_TAB || event.key.key==SDLK_RIGHT || event.key.key==SDLK_DOWN)focus=(focus+1)%4;
                    else if(event.key.key==SDLK_LEFT || event.key.key==SDLK_UP)focus=(focus+3)%4;
                    else if(event.key.key==SDLK_RETURN || event.key.key==SDLK_SPACE)activate(focus);
                } else if(event.type==SDL_EVENT_MOUSE_BUTTON_DOWN && event.button.button==SDL_BUTTON_LEFT) {
                    float x=0,y=0;SDL_RenderCoordinatesFromWindow(renderer,event.button.x,event.button.y,&x,&y);
                    if(y>=435 && y<481) {
                        if(x>=36 && x<252)activate(focus=0);
                        else if(x>=266 && x<482)activate(focus=1);
                        else if(x>=496 && x<652)activate(focus=2);
                        else if(x>=666 && x<804)activate(focus=3);
                    }
                }
            }
            std::vector<std::filesystem::path> files;std::string error;bool busy,picking;
            {std::lock_guard lock(state->mutex);files=state->files;error=state->error;busy=state->busy;picking=state->picking;
                if(state->done && state->success) {result=state->destination/"s1";quit=true;}}
            if(!busy && files.size()==3 && previous_selected!=3)focus=1;
            previous_selected=files.size();
            SDL_SetRenderDrawColor(renderer,20,15,31,255);SDL_RenderClear(renderer);
            auto text=[&](float x,float y,const std::string& label,bool muted=false) {
                SDL_SetRenderDrawColor(renderer,muted?171:255,muted?161:187,muted?187:218,255);if(!font.draw(renderer,x,y,label))SDL_RenderDebugText(renderer,x,y,label.c_str());
            };
            text(36,30,"PINKIE REBORN");text(36,67,"Willkommen! Importiere deine drei Pinkie-Disketten.");
            text(36,97,"Wähle die ADF-Dateien aus oder ziehe sie in dieses Fenster.",true);
            text(36,123,"Dateinamen und Reihenfolge spielen keine Rolle.",true);
            for(size_t i=0;i<3;++i) {
                SDL_FRect row{36,165+float(i)*48,768,40};SDL_SetRenderDrawColor(renderer,43,32,57,255);SDL_RenderFillRect(renderer,&row);
                std::string label="Noch keine Diskette ausgewählt";
                if(i<files.size()) {const auto utf8=files[i].filename().u8string();label.assign(utf8.begin(),utf8.end());if(label.size()>75)label=label.substr(0,72)+"...";}
                text(50,row.y+9,std::to_string(i+1)+".  "+label,i>=files.size());
            }
            if(!error.empty()) {
                const auto friendly=error.find("RNX")!=std::string::npos?"Diese RNX-Ausgabe benötigt noch ein eigenes Grafikprofil.":error;
                for(size_t i=0;i<3 && i*83<friendly.size();++i)text(36,328+float(i)*23,friendly.substr(i*83,83));
            } else text(36,338,busy?"Grafik, Level und Musik werden importiert …":picking?"Wähle deine Disketten im Dateidialog aus.":std::to_string(files.size())+" von 3 Disketten ausgewählt.");
            const std::array<SDL_FRect,4> buttons{{{36,435,216,46},{266,435,216,46},{496,435,156,46},{666,435,138,46}}};
            const std::array<const char*,4> labels{"ADFs auswählen","Importieren","Leeren","Abbrechen"};
            for(int i=0;i<4;++i) {
                const bool enabled=i==3 || (!busy && !picking && (i!=1 || files.size()==3));
                SDL_SetRenderDrawColor(renderer,enabled?(focus==i?119:67):36,enabled?49:31,enabled?100:45,255);SDL_RenderFillRect(renderer,&buttons[i]);
                text(buttons[i].x+14,buttons[i].y+14,labels[i],!enabled);
            }
            text(36,510,"Deine Disketten bleiben unverändert. Vorhandene Imports bleiben erhalten.",true);
            SDL_RenderPresent(renderer);SDL_Delay(16);
        }
    }
    if(worker.joinable())worker.join();
    SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);SDL_QuitSubSystem(SDL_INIT_VIDEO);return result;
}
}
