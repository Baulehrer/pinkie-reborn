#pragma once
#include <cstdint>
#include <map>
#include <span>
#include <string>
#include <vector>
namespace pinkie::import {
using Bytes=std::vector<uint8_t>;
using Files=std::map<std::string,Bytes>;
// Logical Amiga DOS OFS/FFS disks; never executes boot code or writes inputs.
bool read_adf(std::span<const uint8_t> image,Files& files,std::string& error);
}
