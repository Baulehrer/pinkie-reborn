#pragma once
#include "player.hpp"
#include <array>
namespace pinkie {
struct ShopItem {const char* name;uint32_t price;uint16_t upgrade;const char* english;};
inline constexpr std::array<ShopItem,9> shop_items={{
    {"Boxhandschuh",100,2,"Boxing glove"},{"Wasserdaempfung",200,16,"Water damping"},{"Tempo",400,64,"Speed"},
    {"Bruecke",600,1,"Bridge"},{"Sprung",800,4,"Jump"},{"Hanghaftung",1000,8,"Slope grip"},
    {"Wasserfahrzeug",1200,128,"Watercraft"},{"Eisgriff",1500,32,"Ice grip"},{"Extraleben",2000,0,"Extra life"}
}};
struct ShopEntryState {uint16_t upgrades=0;bool on_foot=false;uint32_t parked_coordinates=0;};
ShopEntryState prepare_shop_entry(ShopEntryState state,bool debug=false);
bool buy_shop_item(Player& player,unsigned item);
}
