#pragma once
#include "adf.hpp"
#include "game_hunks.hpp"
#include <array>
namespace pinkie::import {
struct AdfInput {
    std::string name;
    std::span<const uint8_t> bytes;
};
struct GameDisk {
    std::string source;
    Files files; // Original files, including concatenated RNC archives; never overwritten.
};
struct DiskSet {
    std::array<GameDisk, 3> disks; // Game disk numbers, independent of selection order.
    // Some complete crack editions omit publisher screens or alternate music.
    // Asset conversion must handle these explicitly, never borrow private data.
    std::vector<std::string> missing_optional;
    GameHunks game;
};
// Shared resources prefer disk 1, then fall back to disk 2/3 for crack variants.
// World-specific resources must be selected from their owning disk instead.
const Bytes* find_shared_resource(const DiskSet& set, const std::string& name);
// Number of a single game disk, 1 to 3, after checking its files. 0 and the reason if it is none.
int identify_disk(std::span<const uint8_t> image, std::string& error);
// Recognize and validate a complete game disk set. Leaves output unchanged on failure.
bool read_disk_set(std::span<const AdfInput> inputs, DiskSet& output, std::string& error);
// Ordinary resources can have several nested compression layers. Archives such as
// BIGDELTA remain in GameDisk::files and must be decoded by record offset instead.
bool decode_resource(std::span<const uint8_t> input, Bytes& output, std::string& error);
}
