#pragma once
#include <array>
#include <cstdint>
#include <optional>
#include <string_view>
namespace pinkie {
struct StageRoute {uint8_t section=0,node=0;uint16_t global=0;uint32_t resource_offset=0;};
std::optional<StageRoute> stage_route(int section,int node);
std::optional<StageRoute> stage_route(std::string_view name);
struct Campaign {
    std::array<uint8_t,100> available{},traversed{},eggs{};
    uint8_t completed_sections=0;
    void reset(bool debug_unlock=false);
    static std::optional<size_t> index(int section,int node);
    void complete(int section,int node,int delivered);
    void expand(int section,int node);
    void complete_section(int section);
    std::optional<int> select_section(int section,bool left,bool right) const;
    bool finished() const {return completed_sections==31;}
    void toggle_egg(int section,int node,uint8_t bits);
    uint8_t remaining(int section,int node) const;
    void store_remaining(int section,int node,uint8_t mask);
};
}
