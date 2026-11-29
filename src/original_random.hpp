#pragma once
#include <cstdint>
namespace pinkie {
// 0x6e778: byte-table cursor; initial linked state 0x6e3dc/value 0.
struct OriginalRandom {
    uint16_t cursor=100;
    uint8_t value=0;
    uint8_t next();
};
}
