#include "screen_effects.hpp"
#include "sharp_scaler.hpp"
#include <cstdio>
#include <string>
int main(int argc,char** argv){
    const bool gpu=argc>1;
    SDL_SetHint(SDL_HINT_VIDEO_DRIVER,gpu?"x11":"dummy");
    if(!SDL_Init(SDL_INIT_VIDEO))return 1;
    auto* window=SDL_CreateWindow("effects check",640,512,0);
    auto* renderer=SDL_CreateRenderer(window,gpu?"opengl":"software");if(!renderer)return 2;
    pinkie::ScreenEffects effects;SDL_FRect destination{0,0,640,512};
    auto sample=[&](int mode,int strength,int x,int y){
        SDL_SetRenderDrawColor(renderer,255,255,255,255);SDL_RenderClear(renderer);
        if(!effects.draw(renderer,destination,mode,strength))return -1;
        auto* surface=SDL_RenderReadPixels(renderer,nullptr);if(!surface)return -1;
        Uint8 r=0,g=0,b=0,a=0;bool ok=SDL_ReadSurfacePixel(surface,x,y,&r,&g,&b,&a);SDL_DestroySurface(surface);
        return ok?int(r):-1;
    };
    bool ok=sample(0,100,320,255)==255 && sample(1,0,320,255)==255;
    const int scan=sample(1,100,320,255),plain=sample(1,100,320,256);
    ok &= scan>=0 && scan<plain && plain==255;
    const int edge=sample(2,100,0,0),center=sample(2,100,320,256);
    ok &= edge>=0 && edge<center;
    // Texture invalidation after changing preset/intensity must restore output.
    ok &= sample(1,25,320,255)>scan && sample(0,100,320,255)==255;
    if(gpu)ok &= std::string(effects.backend())==(std::string(argv[1])=="--fallback"?"SDL Textur-Fallback":"OpenGL 3.3 Shader");
    std::printf("Backend: %s\n",effects.backend());
    pinkie::SharpScaler sharp;
    auto* source=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_XRGB8888,SDL_TEXTUREACCESS_STATIC,320,256);
    std::vector<Uint32> solid(320*256,0x0080a0c0);ok &= source && SDL_UpdateTexture(source,nullptr,solid.data(),320*4);
    for(float width:{600.0f,640.0f,620.0f}){
        SDL_FRect area{0,0,width,width*.8f};ok &= sharp.draw(renderer,source,area)&&SDL_GetRenderTarget(renderer)==nullptr;
        auto* surface=SDL_RenderReadPixels(renderer,nullptr);if(!surface){ok=false;continue;}
        Uint8 r=0,g=0,b=0,a=0;ok &= SDL_ReadSurfacePixel(surface,100,100,&r,&g,&b,&a)&&r==128&&g==160&&b==192;SDL_DestroySurface(surface);
    }
    sharp.reset();SDL_DestroyTexture(source);
    effects.reset();SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);SDL_Quit();
    std::puts(ok?"Effect fallback: off, strength, scanlines, vignette and cache transitions passed":"Effect fallback failed");return ok?0:3;
}
