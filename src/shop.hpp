#pragma once
#include "player.hpp"
#include <array>
namespace pinkie {
struct ShopItem {const char* name;uint32_t price;uint16_t upgrade;};
inline constexpr std::array<ShopItem,9> shop_items={{
    {"Boxhandschuh",100,2},{"Wasserdaempfung",200,16},{"Tempo",400,64},
    {"Bruecke",600,1},{"Sprung",800,4},{"Hanghaftung",1000,8},
    {"Wasserfahrzeug",1200,128},{"Eisgriff",1500,32},{"Extraleben",2000,0}
}};
struct ShopEntryState {uint16_t upgrades=0;bool on_foot=false;uint32_t parked_coordinates=0;};
ShopEntryState prepare_shop_entry(ShopEntryState state,bool debug=false);
bool buy_shop_item(Player& player,unsigned item);
}
