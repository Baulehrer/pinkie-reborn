#include "title.hpp"
#include <algorithm>
namespace pinkie {
namespace {
void paint_text(const TitleArtwork& art,std::vector<uint8_t>& pens,int x,int y,const std::string& value){const int left=x;for(uint8_t ch:value){if(ch=='\n'){x=left;y+=8;continue;}if(ch!=' '){const auto glyph=std::find_if(art.glyphs.begin(),art.glyphs.end(),[&](const auto& g){return g.character==ch;});if(glyph!=art.glyphs.end())for(int row=0;row<16;++row)for(int col=0;col<8;++col)if(x+col>=0 && x+col<320 && y+row>=0 && y+row<224)pens[(y+row)*320+x+col]=glyph->pens[row*8+col];}x+=8;}}
}
void TitleMenu::open(){password_open=false;letter=cursor=clock=0;timeout=3000;fade=0;colors.fill(0);pending_=Pending::None;sound=0;}
bool Presentation::step(const Assets& assets,bool activate){
    const auto* art=assets.presentation_screen(screen);
    if(!active || !art){active=false;return true;}
    bool changed=false;
    if(phase==0){
        for(size_t i=0;i<colors.size();++i){const auto c=art->palette[i];colors[i]=DisplayPalette::brighten(colors[i],((c.r/17)<<8)|((c.g/17)<<4)|(c.b/17),changed);}
        if(!changed){phase=1;if(last_life || reaction)++screen;}
    }else if(phase==1){
        // 0x7fc34: publisher cards last 250 VBLs. Only the final credits
        // caller (0x80026) polls fire to shorten that wait.
        if((!last_life && !reaction && screen==3 && activate) || !--remaining)phase=2;
    }else{
        for(auto& color:colors)color=DisplayPalette::darken(color,changed);
        if(!changed){
            if(last_life || reaction){active=false;return true;}
            do {++screen;} while(screen<4 && !assets.presentation_screen(screen));
            if(screen>=4){active=false;return true;}
            phase=0;remaining=250;
        }
    }
    return false;
}
void Presentation::draw(const Assets& assets,std::vector<uint32_t>& pixels) const {
    pixels.assign(320*256,0);const auto* art=assets.presentation_screen(screen);if(!art)return;
    for(size_t i=0;i<art->pens.size();++i){const auto c=colors[art->pens[i]];pixels[i]=(uint32_t((c>>8)&15)*17<<16)|(uint32_t((c>>4)&15)*17<<8)|uint32_t(c&15)*17;}
}
TitleAction TitleMenu::step(const TitleArtwork& art,const InputState& input,bool up,bool down,bool activate){
    sound=0;bool changed=false;
    if(fade==0){const auto& palette=password_open?art.text_palette:art.screens[choice].palette;
        for(size_t i=0;i<32;++i){const auto c=palette[i];colors[i]=DisplayPalette::brighten(colors[i],((c.r/17)<<8)|((c.g/17)<<4)|(c.b/17),changed);}if(!changed)fade=1;return TitleAction::None;}
    if(fade==2){
        for(auto& c:colors)c=DisplayPalette::darken(c,changed);
        if(changed)return TitleAction::None;
        fade=0;
        switch(pending_){
        case Pending::Password:password_open=true;letter=cursor=clock=0;password.fill('&');break;
        case Pending::Menu:password_open=false;timeout=3000;break;
        case Pending::NewGame:pending_=Pending::None;return TitleAction::NewGame;
        case Pending::Demo:pending_=Pending::None;return TitleAction::Demo;
        case Pending::None:break;
        }
        pending_=Pending::None;return TitleAction::None;
    }
    if(password_open){
        ++clock;if(!(clock&3)){if(input.left && letter>0){--letter;sound=0x10e;}if(input.right && letter<28){++letter;sound=0x10e;}}
        if(activate){sound=0x78;
            if(letter==28){resume_mask=0;const std::string code(password.begin(),password.end());for(size_t i=0;i<art.passwords.size();++i)if(code==art.passwords[i]){resume_mask=i;break;}pending_=Pending::Menu;fade=2;}
            else if(letter==27){if(cursor>0)--cursor;}
            else{password[cursor]=letter<26?char('A'+letter):'&';if(cursor<7)++cursor;}
        }
    }else{
        if(up && choice>0){--choice;sound=0x78;}if(down && choice<3){++choice;sound=0x78;}
        const bool expired=!--timeout;
        if(activate || expired){
            if(choice==0){pending_=Pending::Password;fade=2;}
            else if(choice==1){pending_=activate?Pending::NewGame:Pending::Demo;fade=2;}
            else{alternate_music=choice==3;timeout=3000;sound=0x10e;}
        }
    }
    return TitleAction::None;
}
void TitleMenu::draw(const TitleArtwork& art,std::vector<uint32_t>& pixels) const {
    std::vector<uint8_t> pens(320*224,0);
    if(!password_open)pens=art.screens[choice].pens;
    else{
        auto text=[&](int x,int y,const std::string& value){paint_text(art,pens,x,y,value);};
        text(24,56,"         ENTER PASSWORD\n\n\n\n\n           ="+std::string(password.begin(),password.end())+"=\n\n\n\n\n=ABCDEFGHIJKLMNOPQRSTUVWXYZ&%^=");
        text(24+letter*8,120,"&-&\n\n\n\n&+&");text(112+cursor*8,80,"&-&");
    }
    pixels.assign(320*256,0);
    for(size_t i=0;i<pens.size();++i){const auto c=colors[pens[i]];pixels[i]=(uint32_t((c>>8)&15)*17<<16)|(uint32_t((c>>4)&15)*17<<8)|uint32_t(c&15)*17;}
}
InputState DemoPlayback::step(const TitleArtwork& art){
    uint16_t control=0x80;
    if(remaining){--remaining;control=held;}
    else if(index<art.demo.size()){held=art.demo[index].first;remaining=art.demo[index].second;++index;}
    else finished=true;
    InputState result;result.left=control&4;result.right=control&8;result.jump=control&1;result.down=control&2;result.fire=!(control&0x80);return result;
}
void TitleMenu::draw_notice(const TitleArtwork& art,uint8_t mask,std::vector<uint32_t>& pixels) const {
    std::vector<uint8_t> pens(320*224,0);
    auto text=[&](int x,int y,const std::string& value){paint_text(art,pens,x,y,value);};
    text(96,64,"HAVE A PASSWORD\n\n\n\n  =        =");
    if(mask<art.passwords.size())text(120,96,art.passwords[mask]);
    pixels.assign(320*256,0);
    for(size_t i=0;i<pens.size();++i){const auto c=colors[pens[i]];pixels[i]=(uint32_t((c>>8)&15)*17<<16)|(uint32_t((c>>4)&15)*17<<8)|uint32_t(c&15)*17;}
}
}
