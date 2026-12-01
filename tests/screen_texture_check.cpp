#include "screen_texture.hpp"
#include <initializer_list>
#include <cstdio>
int main(){
    SDL_SetHint(SDL_HINT_VIDEO_DRIVER,"dummy");
    if(!SDL_Init(SDL_INIT_VIDEO))return 1;
    auto* window=SDL_CreateWindow("Texture transitions",640,512,0);
    auto* renderer=window?SDL_CreateRenderer(window,"software"):nullptr;
    if(!renderer){SDL_DestroyWindow(window);SDL_Quit();return 1;}
    SDL_Texture* texture=nullptr;
    bool ok=pinkie::replace_screen_texture(renderer,texture,320,256);
    auto* original=texture;
    ok &= !pinkie::replace_screen_texture(renderer,texture,0,256) && texture==original;
    for(int width:{456,320,456,320}){
        ok &= pinkie::replace_screen_texture(renderer,texture,width,256);
        float w=0,h=0;ok &= SDL_GetTextureSize(texture,&w,&h) && int(w)==width && int(h)==256;
    }
    SDL_DestroyTexture(texture);SDL_DestroyRenderer(renderer);SDL_DestroyWindow(window);SDL_Quit();
    std::puts(ok?"Texture failure preserves current image; repeated format changes pass":"Texture transition failed");return ok?0:1;
}
