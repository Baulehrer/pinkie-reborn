// Tables are read from the locally imported original-data bank.
constexpr OriginalValues<uint32_t> rebreak_frames{0x757f2,21};
constexpr OriginalValues<int16_t> lift_offsets{0x75870,12};
constexpr OriginalBytes marker_actions{0x77158,96};
struct JumpScript { uint8_t duration,lift;int16_t rise_dx,fall_dx; };
struct JumpScripts {
    JumpScript operator[](size_t index) const {
        if(index>=2)throw std::out_of_range("Jump script index");
        const size_t address=0x771b8+index*8;
        const auto* bytes=original_bytes(address,8);
        const OriginalValues<int16_t> words{address+2,2};
        return {bytes[0],bytes[1],words[0],words[1]};
    }
};
constexpr JumpScripts jump_scripts{};
