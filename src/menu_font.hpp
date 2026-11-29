#pragma once
#include <SDL3/SDL.h>
#include "platform_paths.hpp"
#include <ft2build.h>
#include FT_FREETYPE_H
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <map>
#include <string>
#include <vector>
namespace pinkie {
class MenuFont {
public:
    ~MenuFont(){reset();if(face_)FT_Done_Face(face_);if(library_)FT_Done_FreeType(library_);}
    void reset(){for(auto& [key,value]:cache_){(void)key;SDL_DestroyTexture(value.texture);}cache_.clear();}
    bool draw(SDL_Renderer* renderer,float x,float y,const std::string& text){
        if(!initialize())return false;
        float sx=1,sy=1;SDL_GetRenderScale(renderer,&sx,&sy);
        const int size=std::clamp(int(std::lround(15*sy)),12,128);
        auto key=std::make_pair(size,text);auto it=cache_.find(key);
        if(it==cache_.end()){
            if(cache_.size()>=256)reset();
            FT_Set_Pixel_Sizes(face_,0,size);const auto codes=decode(text);
            int width=2;for(auto code:codes)if(!FT_Load_Char(face_,code,FT_LOAD_RENDER))width+=int(face_->glyph->advance.x>>6);
            const int height=int(face_->size->metrics.height>>6)+4,baseline=int(face_->size->metrics.ascender>>6)+2;
            if(width>16384 || height<1)return false;
            std::vector<Uint32> pixels(size_t(width)*height,0);int cursor=1;
            for(auto code:codes){
                if(FT_Load_Char(face_,code,FT_LOAD_RENDER))continue;
                const auto& g=*face_->glyph;
                for(unsigned row=0;row<g.bitmap.rows;++row)for(unsigned col=0;col<g.bitmap.width;++col){
                    const int px=cursor+g.bitmap_left+int(col),py=baseline-g.bitmap_top+int(row);
                    if(px>=0 && px<width && py>=0 && py<height){
                        const unsigned srcrow=g.bitmap.pitch>=0?row:g.bitmap.rows-1-row;
                        const auto alpha=g.bitmap.buffer[srcrow*unsigned(std::abs(g.bitmap.pitch))+col];
                        pixels[size_t(py)*width+px]=(Uint32(alpha)<<24)|0xffffff;
                    }
                }
                cursor+=int(g.advance.x>>6);
            }
            auto* texture=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STATIC,width,height);
            if(!texture)return false;
            if(!SDL_UpdateTexture(texture,nullptr,pixels.data(),width*4)||!SDL_SetTextureBlendMode(texture,SDL_BLENDMODE_BLEND)){SDL_DestroyTexture(texture);return false;}
            it=cache_.emplace(key,Entry{texture,width,height}).first;
        }
        Uint8 r,g,b,a;SDL_GetRenderDrawColor(renderer,&r,&g,&b,&a);
        SDL_SetTextureColorMod(it->second.texture,r,g,b);SDL_SetTextureAlphaMod(it->second.texture,a);
        SDL_FRect rectangle{x,y,it->second.width/sx,it->second.height/sy};return SDL_RenderTexture(renderer,it->second.texture,nullptr,&rectangle);
    }
private:
    struct Entry{SDL_Texture* texture;int width,height;};
    std::vector<unsigned char> font_data_;
    std::map<std::pair<int,std::string>,Entry> cache_;FT_Library library_=nullptr;FT_Face face_=nullptr;bool attempted_=false;
    bool initialize(){
        if(attempted_)return face_!=nullptr;
        attempted_=true;if(FT_Init_FreeType(&library_))return false;
        std::vector<std::filesystem::path> roots;
        if(const char* base=SDL_GetBasePath())roots.emplace_back(utf8_path(base)/PINKIE_RELATIVE_RESOURCES);
        roots.emplace_back(utf8_path(PINKIE_INSTALLED_RESOURCES));
        if(*PINKIE_DEFAULT_RESOURCES)roots.emplace_back(utf8_path(PINKIE_DEFAULT_RESOURCES));
        for(const auto& root:roots){
            const auto path=root/"fonts/DejaVuSans.ttf";std::ifstream input(path,std::ios::binary);
            if(!input)continue;
            font_data_.assign(std::istreambuf_iterator<char>(input),{});
            if(input.bad() || font_data_.empty() || font_data_.size()>16*1024*1024)continue;
            if(!FT_New_Memory_Face(library_,font_data_.data(),static_cast<FT_Long>(font_data_.size()),0,&face_))return true;
        }
        return false;
    }
    static std::vector<unsigned> decode(const std::string& text){
        std::vector<unsigned> result;for(size_t i=0;i<text.size();){
            unsigned c=static_cast<unsigned char>(text[i++]);int extra=0;
            if(c>=0xf0){c&=7;extra=3;}else if(c>=0xe0){c&=15;extra=2;}else if(c>=0xc0){c&=31;extra=1;}
            for(int j=0;j<extra;++j){if(i>=text.size() || (static_cast<unsigned char>(text[i])&0xc0)!=0x80){c='?';break;}c=(c<<6)|(static_cast<unsigned char>(text[i++])&63);}
            result.push_back(c);
        }return result;
    }
};
}
