#pragma once
#ifndef __EMSCRIPTEN__
#include <SDL3/SDL.h>
#include "platform_paths.hpp"
#include <memory>
#include <mutex>
#include <optional>
namespace pinkie {
class SaveDialog {
public:
    struct Result {std::filesystem::path path;bool importing=false;};
private:
    struct State {std::mutex mutex;bool picking=false;std::optional<Result> result;};
    struct Request {std::shared_ptr<State> state;bool importing;};
    std::shared_ptr<State> state_=std::make_shared<State>();
    static void SDLCALL chosen(void* data,const char* const* paths,int){
        std::unique_ptr<Request> request(static_cast<Request*>(data));std::lock_guard lock(request->state->mutex);
        request->state->picking=false;
        if(!paths)request->state->result=Result{{},request->importing};
        else if(*paths)request->state->result=Result{utf8_path(*paths),request->importing};
    }
public:
    void open(SDL_Window* window,bool importing){
        {std::lock_guard lock(state_->mutex);if(state_->picking)return;state_->picking=true;}
        static const SDL_DialogFileFilter filter={"Pinkie-Spielstand","pinkiesave"};
        auto* request=new Request{state_,importing};
        if(importing)SDL_ShowOpenFileDialog(chosen,request,window,&filter,1,nullptr,false);
        else SDL_ShowSaveFileDialog(chosen,request,window,&filter,1,"Pinkie.pinkiesave");
    }
    std::optional<Result> take(){std::lock_guard lock(state_->mutex);auto result=std::move(state_->result);state_->result.reset();return result;}
};
}
#endif
