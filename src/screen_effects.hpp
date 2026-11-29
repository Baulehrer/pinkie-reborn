#pragma once
#include <SDL3/SDL.h>
#include <algorithm>
#include <cmath>
#include <vector>
#include "gl_effect.hpp"
namespace pinkie {
// SDL presentation fallback. Alpha texture compositing also works without a
// custom shader backend; original framebuffer and overlay text stay untouched.
class ScreenEffects {
public:
    ~ScreenEffects(){reset();}
    const char* backend()const{return gpu_.ready()?"OpenGL 3.3 Shader":"SDL Textur-Fallback";}
    void reset(){gpu_.reset();if(texture_)SDL_DestroyTexture(texture_);texture_=nullptr;mode_=-1;}
    bool draw(SDL_Renderer* renderer,const SDL_FRect& destination,int mode,int strength){
        if(mode<=0 || strength<=0)return true;
        if(gpu_.draw(renderer,destination,mode,strength))return true;
        mode=std::clamp(mode,1,2);strength=std::clamp(strength,0,100);
        if(!texture_ || mode!=mode_ || strength!=strength_){
            if(texture_){SDL_DestroyTexture(texture_);}
            texture_=nullptr;std::vector<Uint32> pixels(640*512);
            for(int y=0;y<512;++y)for(int x=0;x<640;++x){
                const double nx=(x-319.5)/320,ny=(y-255.5)/256;
                int alpha=(y&1)?strength*90/100:0;
                if(mode==2)alpha+=int(std::min(1.0,(nx*nx+ny*ny)*.5)*strength*.55);
                pixels[y*640+x]=Uint32(std::min(alpha,190))<<24;
            }
            texture_=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STATIC,640,512);
            if(!texture_)return false;
            if(!SDL_UpdateTexture(texture_,nullptr,pixels.data(),640*int(sizeof(Uint32))) ||
               !SDL_SetTextureBlendMode(texture_,SDL_BLENDMODE_BLEND) ||
               !SDL_SetTextureScaleMode(texture_,SDL_SCALEMODE_LINEAR)){reset();return false;}
            mode_=mode;strength_=strength;
        }
        return SDL_RenderTexture(renderer,texture_,nullptr,&destination);
    }
private:
    GLEffect gpu_;
    SDL_Texture* texture_=nullptr;int mode_=-1,strength_=-1;
};
}
