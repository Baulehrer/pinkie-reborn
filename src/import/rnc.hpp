#pragma once
#include "adf.hpp"
namespace pinkie::import {
struct RncRecord { size_t offset; Bytes data; };
// Read a complete sequence of frames with optional word-alignment/final zero padding.
// Record offsets refer to the original input. Output is unchanged on error.
bool unpack_rnc_archive(std::span<const uint8_t> input, std::vector<RncRecord>& records,
                        std::string& error);
// Decode one method-1 frame, validating both CRCs. Output is unchanged on error.
// consumed permits callers to process concatenated frames.
bool unpack_rnc(std::span<const uint8_t> input, Bytes& output,
                size_t& consumed, std::string& error);
}
