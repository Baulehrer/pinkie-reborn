#pragma once
#include "assets.hpp"
#include "display.hpp"
#include "player.hpp"
namespace pinkie {
enum class TitleAction {None,NewGame,Demo};
struct Presentation {
    bool active=false;
    bool last_life=false;
    bool reaction=false;
    int screen=0,phase=0,remaining=250;
    std::array<uint16_t,32> colors{};
    bool step(const Assets& assets,bool activate);
    void draw(const Assets& assets,std::vector<uint32_t>& pixels) const;
};
struct TitleMenu {
    int choice=1,letter=0,cursor=0,clock=0,timeout=3000,fade=0;
    bool password_open=false,alternate_music=false;
    uint8_t resume_mask=0;
    std::array<char,8> password{'&','&','&','&','&','&','&','&'};
    std::array<uint16_t,32> colors{};
    int sound=0;
    void open();
    TitleAction step(const TitleArtwork& art,const InputState& input,bool up,bool down,bool activate);
    void draw(const TitleArtwork& art,std::vector<uint32_t>& pixels) const;
    void draw_notice(const TitleArtwork& art,uint8_t mask,std::vector<uint32_t>& pixels) const;
private:
    enum class Pending {None,Password,Menu,NewGame,Demo};
    Pending pending_=Pending::None;
};
struct DemoPlayback {
    size_t index=0;
    uint16_t held=0x80,remaining=0;
    bool finished=false;
    InputState step(const TitleArtwork& art);
};
}
