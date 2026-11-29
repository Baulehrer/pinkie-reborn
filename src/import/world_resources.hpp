#pragma once
#include "disk_set.hpp"
namespace pinkie::import {
// Pack a single ordinary level directly from its original MAP/LST/OBJ files.
// The result is one PKLV record, without the pack header.
bool convert_level(const Files& source, const std::string& name, Bytes& record, std::string& error);
// Generate core resources for all five worlds in memory. Keys are sN/filename.
// Presentation, shop, boss and graphic-animation packs are separate converters;
// this function alone does not produce a complete installable game.
// RNX levels are supported by convert_level; its graphics address profile is pending.
bool convert_world_resources(const DiskSet& source, Files& output, std::string& error);
// Generate the original-layout runtime data, including shop, bosses, ending,
// both music families, composed screens, maps and world graphic animations.
bool convert_gameplay_resources(const DiskSet& source, Files& output, std::string& error);
}
