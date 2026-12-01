#pragma once
#include <SDL3/SDL.h>
namespace pinkie {
// Keep the current image usable until allocation of its replacement succeeds.
inline bool replace_screen_texture(SDL_Renderer* renderer,SDL_Texture*& current,int width,int height) {
    auto* next=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_XRGB8888,SDL_TEXTUREACCESS_STREAMING,width,height);
    if(!next)return false;
    SDL_DestroyTexture(current);current=next;return true;
}
}
