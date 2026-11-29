#include "shop.hpp"
namespace pinkie {
ShopEntryState prepare_shop_entry(ShopEntryState state,bool debug){
    if(state.on_foot){state.on_foot=false;state.upgrades=0;state.parked_coordinates=0;}
    if(debug)state.upgrades=65535;
    return state;
}
bool buy_shop_item(Player& player,unsigned item){
    if(item>=shop_items.size())return false;
    const auto& product=shop_items[item];
    if((product.upgrade && (player.upgrades&product.upgrade)) ||
       static_cast<int32_t>(player.money)<static_cast<int32_t>(product.price)){
        player.sound_event=0x15c;return false;
    }
    player.money-=product.price;player.score-=product.price;
    player.upgrades|=product.upgrade;
    if(!product.upgrade)player.lives=static_cast<int16_t>(player.lives+1);
    player.sound_event=0x162;return true;
}
}
