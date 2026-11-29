#pragma once
#include <array>
#include <cstdint>
#include <string>
#include <vector>
namespace pinkie {
struct SoundWrite {
    uint32_t address=0,value=0;
    unsigned size=0;
};
// Original SFX script interpreter and its single reserved audio channel.
class SoundEffects {
public:
    bool load(const std::string& path,std::string& error);
    void reset();
    void tick(uint16_t event=1);
    void mix(int16_t* stereo,unsigned frames,int music_volume=100,int effect_volume=100);
    bool loaded() const {return !data_.empty();}
    const std::array<uint8_t,60>& state() const {return channel_;}
    const std::vector<SoundWrite>& writes() const {return writes_;}
    const std::vector<uint8_t>& samples() const {return samples_;}
    uint8_t priority() const {return priority_;}
    uint8_t music_mask() const {return music_mask_;}
private:
    std::vector<uint8_t> data_,samples_;
    std::array<uint32_t,50> sample_addresses_{};
    std::array<uint8_t,60> channel_{};
    std::vector<SoundWrite> writes_;
    uint8_t priority_=0,music_mask_=15;
    uint32_t loop_address_=0,loop_length_=0,voice_address_=0,voice_length_=0,voice_index_=0;
    uint16_t period_=0,volume_=0;
    uint64_t phase_=0;
    bool playing_=false;
    uint8_t byte(uint32_t address) const;
    uint16_t word(uint32_t address) const;
    uint32_t longword(uint32_t address) const;
    uint16_t w(unsigned offset) const;
    uint32_t l(unsigned offset) const;
    void w(unsigned offset,uint16_t value);
    void l(unsigned offset,uint32_t value);
    void emit(uint32_t address,unsigned size,uint32_t value);
    void clear_modulation();
    void trigger(uint16_t event);
    void modulate();
    void interpret();
    void instrument();
};
}
