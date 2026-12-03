#pragma once
#include "campaign.hpp"
#include "original_random.hpp"
#include "checkpoint.hpp"
#include <filesystem>
#include <string>
#include <vector>
namespace pinkie {
struct SaveProgress {
    Campaign campaign;
    std::string level;
    uint32_t score=0;
    int lives=4;
    uint16_t upgrades=0;
    OriginalRandom random;
    bool on_map=false,section_select=false,map_on_foot=false;
    uint8_t selected_section=0,map_section=0,map_node=1,parked_node=0;
    uint32_t parked_frame=0x83ef2;
    Checkpoint checkpoint{};
    Vehicle parked_vehicle{};
    std::string checkpoint_level{}; // Portable level name, never a catalog index.

};
bool same_progress_checkpoint(const SaveProgress& a,const SaveProgress& b);
std::vector<uint8_t> encode_progress(const SaveProgress& value);
bool decode_progress(const std::vector<uint8_t>& bytes,SaveProgress& value,std::string& error);
bool read_progress(const std::filesystem::path& path,SaveProgress& value,std::string& error);
bool write_progress(const std::filesystem::path& path,const SaveProgress& value,std::string& error);
}
