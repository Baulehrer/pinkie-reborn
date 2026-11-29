#pragma once
#include <cstdint>
#include <string_view>
#include <vector>
namespace pinkie {
// Compact host-interface lettering. Five columns, seven rows, one-pixel spacing.
inline void draw_ui_text(std::vector<uint32_t>& pixels,int x,int y,std::string_view text,uint32_t color=0xeeeeee){
    static constexpr uint8_t letters[][5]={
        {126,17,17,17,126},{127,73,73,73,54},{62,65,65,65,34},
        {127,65,65,34,28},{127,73,73,73,65},{127,9,9,9,1},
        {62,65,73,73,122},{127,8,8,8,127},{0,65,127,65,0},
        {32,64,65,63,1},{127,8,20,34,65},{127,64,64,64,64},
        {127,2,12,2,127},{127,4,8,16,127},{62,65,65,65,62},
        {127,9,9,9,6},{62,65,81,33,94},{127,9,25,41,70},
        {70,73,73,73,49},{1,1,127,1,1},{63,64,64,64,63},
        {31,32,64,32,31},{63,64,56,64,63},{99,20,8,20,99},
        {3,4,120,4,3},{97,81,73,69,67},
        {62,81,73,69,62},{0,66,127,64,0},{98,81,73,73,70},
        {34,65,73,73,54},{24,20,18,127,16},{39,69,69,69,57},
        {60,74,73,73,48},{1,113,9,5,3},{54,73,73,73,54},
        {6,73,73,41,30}
    };
    for(char character:text){
        if(character>='a' && character<='z')character-=32;
        const uint8_t* glyph=nullptr;
        if(character>='A' && character<='Z')glyph=letters[character-'A'];
        else if(character>='0' && character<='9')glyph=letters[26+character-'0'];
        uint8_t punctuation[5]={};
        if(character=='-')for(auto& column:punctuation)column=8;
        if(character=='/') {punctuation[0]=64;punctuation[1]=32;punctuation[2]=16;punctuation[3]=8;punctuation[4]=4;}
        if(character==':')punctuation[2]=36;
        if(!glyph)glyph=punctuation;
        for(int column=0;column<5;++column)for(int row=0;row<7;++row){
            const int px=x+column,py=y+row;
            if((glyph[column]&(1<<row)) && px>=0 && px<320 && py>=0 && py<256)
                pixels[py*320+px]=color;
        }
        x+=6;
    }
}
}
