#pragma once
#include "disk_set.hpp"
namespace pinkie::import {
// Internal conversion stage. Mutates only the caller's temporary output map;
// throws on unsupported or malformed original resources. No game code executes.
void add_presentation_resources(const DiskSet& source,const Bytes& image,Files& output);
// Bounded data operations exposed for synthetic verification.
void paint_original_text(std::span<const uint8_t> image,Bytes& planar,size_t text,unsigned x,unsigned y);
void apply_picture_delta(Bytes& planar,std::span<const uint8_t> delta);
void advance_world_graphics(std::array<uint8_t,240>& graphics,int section,unsigned tick);
void fit_planet_bitmap(Bytes& bitmap,GameLayout layout);
}
