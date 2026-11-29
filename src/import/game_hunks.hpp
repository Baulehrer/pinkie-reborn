#pragma once
#include "adf.hpp"
#include <array>
namespace pinkie::import {
struct Relocation { uint32_t offset; uint32_t target; };
struct GameHunk {
    Bytes code;
    size_t bss_size=0;
    std::vector<Relocation> relocations;
    size_t size() const { return code.empty()?bss_size:code.size(); }
};
enum class GameLayout { Original, Rnx };
struct GameHunks {
    GameLayout layout=GameLayout::Original;
    std::array<GameHunk,4> hunks;
};
// Extract the four game hunks from supported executable wrappers, without
// executing crack/trainer/boot code. All output changes are transactional.
bool read_game_hunks(std::span<const uint8_t> program, GameHunks& output, std::string& error);
// Reconstruct original relocated address space for resource conversion only.
Bytes link_game_hunks(const GameHunks& game);
}
