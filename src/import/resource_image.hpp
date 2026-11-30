#pragma once
#include "game_hunks.hpp"
#include "game_data_format.hpp"
namespace pinkie::import {
// Native resource extraction uses one address space for both supported revisions.
// RNX additionally carries its own static pixels in an extraction-only tail.
Bytes make_resource_image(const GameHunks& game);
// Address and command dialect conversions; no original instructions are executed.
uint32_t rnx_resource_address(uint32_t address);
uint32_t rnx_sample_address(uint32_t address);
uint32_t rnx_animation_word(uint32_t value);
}
