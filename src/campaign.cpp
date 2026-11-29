#include "campaign.hpp"
namespace pinkie {
namespace {
// Original 0x6818e: 16-byte rows. Nodes 1/13 route to shop/endgame;
// The boss is node 12 except in section 2 (node 11). Section 3 swaps
// its first two stages.
constexpr uint8_t routes[5][16]={
    {98,0,1,2,3,4,5,6,7,8,9,19,97,0,0,0},
    {78,0,1,2,3,4,5,6,7,8,19,9,77,0,0,0},
    {58,1,0,2,3,4,5,6,7,8,9,19,57,0,0,0},
    {38,0,1,2,3,4,5,6,7,8,9,19,37,0,0,0},
    {18,0,1,2,3,4,5,6,7,8,9,19,17,0,0,0}
};
}
std::optional<StageRoute> stage_route(int section,int node){
    if(section<0 || section>=5 || node<1 || node>13)return {};
    const uint16_t global=section*20+routes[section][node-1];
    return StageRoute{static_cast<uint8_t>(section),static_cast<uint8_t>(node),global,uint32_t(global)*4};
}
std::optional<StageRoute> stage_route(std::string_view name){
    if(name.size()==6 && name[0]=='S' && name[1]>='1' && name[1]<='5' && name.substr(2)=="BOSS"){
        const int section=name[1]-'1';
        for(int node=1;node<=13;++node){const auto route=stage_route(section,node);if(route->global==section*20+19)return route;}
    }
    if(name.size()!=5 || name[0]!='S' || name[1]<'1' || name[1]>'5' || name[2]!='L' || name[3]<'0' || name[3]>'9' || name[4]<'0' || name[4]>'9')return {};
    const int section=name[1]-'1',level=(name[3]-'0')*10+name[4]-'0';
    if(level<1 || level>10)return {};
    for(int node=1;node<=13;++node){const auto route=stage_route(section,node);if(route->global==section*20+level-1)return route;}
    return {};
}
std::optional<size_t> Campaign::index(int section,int node){
    if(section<0 || section>=5 || node<1 || node>20)return {};
    return section*20+node-1;
}
void Campaign::reset(bool debug_unlock){
    completed_sections=0;
    available.fill(debug_unlock?1:0);traversed.fill(0);eggs.fill(7);
    for(size_t section=0;section<5;++section){available[section*20]=1;eggs[section*20]=0;}
    for(size_t i:{size_t(11),size_t(30),size_t(51),size_t(71),size_t(91)})eggs[i]=0;
}
void Campaign::complete(int section,int node,int delivered){
    if(const auto i=index(section,node);i && delivered>=1 && !available[*i])available[*i]=1;
}
void Campaign::expand(int section,int node){
    if(const auto i=index(section,node);i && available[*i]==1){
        ++available[*i];traversed[*i]=255;
    }
}
void Campaign::complete_section(int section){
    if(section>=0 && section<5)completed_sections|=uint8_t(1u<<section);
}
std::optional<int> Campaign::select_section(int section,bool left,bool right) const {
    if(section<0 || section>=5 || finished())return {};
    // Original 0x80142..0x801b2: left first, then right; completed
    // sections are skipped even when the direction is not held.
    if(left)section=(section+4)%5;
    while(completed_sections&(1u<<section))section=(section+4)%5;
    if(right)section=(section+1)%5;
    while(completed_sections&(1u<<section))section=(section+1)%5;
    return section;
}
void Campaign::toggle_egg(int section,int node,uint8_t bits){if(const auto i=index(section,node))eggs[*i]^=bits;}
uint8_t Campaign::remaining(int section,int node) const {const auto i=index(section,node);return i?eggs[*i]:0;}
void Campaign::store_remaining(int section,int node,uint8_t mask){if(const auto i=index(section,node))eggs[*i]=mask;}
}
