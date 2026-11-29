#pragma once
#include <SDL3/SDL.h>
#include <algorithm>
#include <cmath>
namespace pinkie {
class SharpScaler {
public:
    ~SharpScaler(){reset();}
    void reset(){if(target_)SDL_DestroyTexture(target_);target_=nullptr;factor_=0;}
    bool draw(SDL_Renderer* renderer,SDL_Texture* source,const SDL_FRect& destination){
        const int factor=std::clamp(int(std::ceil(std::min(destination.w/320,destination.h/256))),1,12);
        if(!target_ || factor_!=factor){
            reset();target_=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_XRGB8888,SDL_TEXTUREACCESS_TARGET,320*factor,256*factor);
            if(!target_)return false;
            factor_=factor;SDL_SetTextureScaleMode(target_,SDL_SCALEMODE_LINEAR);
        }
        auto* previous=SDL_GetRenderTarget(renderer);
        if(!SDL_SetRenderTarget(renderer,target_))return false;
        SDL_SetTextureScaleMode(source,SDL_SCALEMODE_NEAREST);
        const bool ok=SDL_RenderTexture(renderer,source,nullptr,nullptr);
        const bool restored=SDL_SetRenderTarget(renderer,previous);
        if(!ok || !restored)return false;
        return SDL_RenderTexture(renderer,target_,nullptr,&destination);
    }
private:
    SDL_Texture* target_=nullptr;int factor_=0;
};
}
