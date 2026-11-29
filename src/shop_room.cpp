#include "shop_room.hpp"
#include "idle.hpp"
namespace pinkie {
namespace {
void word(int32_t& value,int16_t high){value=static_cast<int32_t>((uint32_t(uint16_t(high))<<16)|(uint32_t(value)&65535));}
}
bool ShopRoomState::start(const Assets& assets,const Player& account,const std::array<bool,9>& sold){
    ready=false;entry_started=false;entry={};exit={};effects={};
    const auto* room=assets.shop_room();
    if(!room || room->classes.size()!=256 || room->level.w<27 || room->level.h<8)return false;
    physics=assets.shop_physics();level=room->level;level.zero_collision_padding=true;
    actor=Player{};actor.spawn(457,32);actor.upgrades=account.upgrades;actor.section=account.section;
    actor.physics_tick=209;entry={};exit.reset();effects.reset();ready=true;stock(account,sold);return true;
}
void ShopRoomState::begin_entry(){if(ready){entry.begin(actor,exit);entry_started=true;}}
void ShopRoomState::stock(const Player& account,const std::array<bool,9>& sold){
    if(!ready)return;
    for(unsigned item=0;item<9;++item){
        const size_t cell=6*level.w+item*3;
        if(sold[item]){level.ids[cell]=18;level.ids[cell+1]=19;level.ids[cell+level.w]=38;level.ids[cell+level.w+1]=39;}
        else if(static_cast<int32_t>(account.money)<static_cast<int32_t>(shop_items[item].price) && level.ids[cell]!=18){
            level.ids[cell]=177;level.ids[cell+1]=178;level.ids[cell+level.w]=197;level.ids[cell+level.w+1]=198;
        }
    }
}
bool ShopRoomState::step(Player& account,std::array<bool,9>& sold,const InputState& input){
    if(!ready)return false;
    const uint16_t control=(input.fire?0:0x80)|(input.jump?1:0)|(input.down?2:0)|(input.left?4:0)|(input.right?8:0);
    stock(account,sold);actor.upgrades=account.upgrades;
    if(entry.active){entry.step(actor,exit,physics,level,input);account.sound_event=actor.sound_event;effects.step();return false;}
    if(exit.handler){
        ++actor.physics_tick;actor.sound_event=0;
        const bool done=exit.step(actor,control);account.sound_event=actor.sound_event;effects.step(!done);
        return done;
    }
    step_player(actor,physics,level,input);
    if((actor.flags&0x40000000) && !actor.vx && !input.left && !input.right)step_idle_pose(actor,actor.physics_tick-1);
    account.sound_event=actor.sound_event;
    if(actor.physics_tick-1>208 && static_cast<int16_t>(uint32_t(actor.vy)>>16)>2){
        const int column=(static_cast<int16_t>(uint32_t(actor.x)>>16)+12-kMapOriginX)>>4;
        const int row=(static_cast<int16_t>(uint32_t(actor.y)>>16)+35)>>4;
        if(column>=0 && column<level.w && row>=0 && row+2<level.h){
            size_t cell=row*level.w+column;const auto tile=level.ids[cell];
            constexpr int baskets[][3]={{180,181,41},{183,184,43},{186,187,167},{188,189,61},{191,192,63}};
            for(const auto& basket:baskets)if(tile==basket[0] || tile==basket[1]){
                if(tile==basket[1]){if(!column)break;--cell;}
                const auto code=level.ids[cell+level.w];
                if(code==177 || code==18)account.sound_event=0x15c;
                else {
                    word(actor.vy,-4);level.ids[cell]=basket[2];level.ids[cell+1]=basket[2]+1;
                    if(code<=16 && !(code&1) && buy_shop_item(account,code/2)){
                        sold[code/2]=true;effects.purchase(int(cell%level.w),row);
                    }
                }
                break;
            }
        }
    }
    // Ceiling correction precedes the boarding test in the original shop caller.
    if(static_cast<int16_t>(uint32_t(actor.y)>>16)<=6 || (uint32_t(actor.y)>>24)==255){
        actor.jump_ticks=actor.forced_jump_ticks=0;word(actor.y,7);actor.vy=0;
    }
    stock(account,sold);finish_player_tick(actor);
    const bool leaving=static_cast<int16_t>(uint32_t(actor.x)>>16)>470 && actor.mode==PlayerMode::Normal;
    if(leaving && scripted_exit){exit.begin(actor);exit.step(actor,control);effects.step();return false;}
    effects.step();return leaving;
}
}
