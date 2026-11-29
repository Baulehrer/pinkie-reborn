#pragma once
#include <SDL3/SDL.h>
#include "settings.hpp"
namespace pinkie {
class DisplayChange {
public:
    const Settings& preview()const{return candidate_;}
    bool pending()const{return pending_;}
    int seconds(Uint64 now=SDL_GetTicks())const{return pending_&&now<deadline_?int((deadline_-now+999)/1000):0;}
    bool begin(SDL_Window* window,const Settings& candidate,SDL_DisplayID display=0,Uint64 now=SDL_GetTicks()){
        if(pending_)return false;
        SDL_GetWindowPosition(window,&x_,&y_);SDL_GetWindowSize(window,&w_,&h_);
        fullscreen_=(SDL_GetWindowFlags(window)&SDL_WINDOW_FULLSCREEN)!=0;
        candidate_=candidate;pending_=true;deadline_=now+15000;
        bool ok=SDL_SetWindowFullscreen(window,false);
        if(display)ok=SDL_SetWindowPosition(window,SDL_WINDOWPOS_CENTERED_DISPLAY(display),SDL_WINDOWPOS_CENTERED_DISPLAY(display))&&ok;
        ok=SDL_SetWindowSize(window,candidate.width,candidate.height)&&ok;
        if(candidate.fullscreen)ok=SDL_SetWindowFullscreen(window,true)&&ok;
        if(!ok){revert(window);return false;}
        return true;
    }
    void confirm(Settings& settings){if(pending_){settings=candidate_;pending_=false;}}
    bool revert(SDL_Window* window){
        if(!pending_)return true;
        bool ok=SDL_SetWindowFullscreen(window,false);
        ok=SDL_SetWindowSize(window,w_,h_)&&ok;
        SDL_SetWindowPosition(window,x_,y_);
        if(fullscreen_)ok=SDL_SetWindowFullscreen(window,true)&&ok;
        pending_=false;return ok;
    }
    bool expire(SDL_Window* window,Uint64 now=SDL_GetTicks()){
        if(!pending_||now<deadline_)return false;
        revert(window);return true;
    }
private:
    bool pending_=false,fullscreen_=false;int x_=0,y_=0,w_=640,h_=512;Uint64 deadline_=0;Settings candidate_;
};
}
