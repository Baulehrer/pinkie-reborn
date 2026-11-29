#include "original_random.hpp"
#include "original_data.hpp"
namespace pinkie {
namespace { constexpr OriginalBytes bytes{0x6e378,1024}; }
uint8_t OriginalRandom::next() { cursor=static_cast<uint16_t>((cursor+1)&1023);value=bytes[cursor];return value; }
}
