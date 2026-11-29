// Adapted from Simon Tatham's MIT-licensed RNC decoder via the project exporter.
// See resources/licenses/RNC-MIT.txt for the retained copyright and license.
#include "rnc.hpp"
#include <array>
#include <stdexcept>

namespace pinkie::import {
namespace {
void require(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}
uint32_t be(std::span<const uint8_t> data, size_t offset, size_t count) {
    uint32_t value = 0;
    for (size_t i = 0; i < count; ++i) value = (value << 8) | data[offset + i];
    return value;
}
uint16_t crc(std::span<const uint8_t> data) {
    uint16_t value = 0;
    for (auto byte : data) {
        value ^= byte;
        for (int i = 0; i < 8; ++i)
            value = (value >> 1) ^ ((value & 1) ? 0xa001 : 0);
    }
    return value;
}
struct Bits {
    std::span<const uint8_t> data;
    size_t pos = 0;
    uint64_t buffer = 0;
    int count = 16;
    uint32_t word() const {
        return (pos < data.size() ? data[pos] : 0u) |
               (pos + 1 < data.size() ? uint32_t(data[pos + 1]) << 8 : 0u);
    }
    explicit Bits(std::span<const uint8_t> bytes) : data(bytes) { buffer = word(); }
    uint32_t read(int n) {
        require(pos <= data.size() + 2 && n >= 0 && n <= 30, "Truncated RNC bitstream");
        uint32_t value = 0;
        int taken = 0;
        while (taken < n) {
            const int step = (n - taken > 16) ? 16 : n - taken;
            value |= uint32_t(buffer & ((uint64_t(1) << step) - 1)) << taken;
            buffer >>= step;
            count -= step;
            if (count < 16) {
                pos += 2;
                buffer |= uint64_t(word()) << count;
                count += 16;
            }
            taken += step;
        }
        return value;
    }
    void literal(Bytes& out, size_t length) {
        require(pos <= data.size() && length <= data.size() - pos, "Truncated RNC literals");
        out.insert(out.end(), data.begin() + pos, data.begin() + pos + length);
        pos += length;
        count = count > 16 ? count - 16 : 0;
        buffer &= (uint64_t(1) << count) - 1;
        buffer |= uint64_t(word()) << count;
        count += 16;
    }
};
struct Code { uint32_t bits; int length; int symbol; };
using Table = std::vector<Code>;
Table table(Bits& bits) {
    auto count = bits.read(5);
    std::array<int, 32> lengths{};
    for (size_t i = 0; i < count; ++i) lengths[i] = bits.read(4);
    Table result;
    uint32_t code = 0;
    for (int length = 1; length <= 15; ++length) {
        for (size_t symbol = 0; symbol < count; ++symbol) {
            if (lengths[symbol] != length) continue;
            require(code < (1u << length), "Oversubscribed RNC Huffman table");
            uint32_t reversed = 0;
            for (int i = 0; i < length; ++i) reversed = (reversed << 1) | ((code >> i) & 1);
            result.push_back({reversed, length, int(symbol)});
            ++code;
        }
        code <<= 1;
    }
    return result;
}
uint32_t value(const Table& codes, Bits& bits) {
    for (auto code : codes) {
        if ((bits.buffer & ((1u << code.length) - 1)) != code.bits) continue;
        bits.read(code.length);
        if (code.symbol < 2) return code.symbol;
        auto base = 1u << (code.symbol - 1);
        return base | bits.read(code.symbol - 1);
    }
    throw std::runtime_error("Invalid RNC Huffman code");
}
}
bool unpack_rnc(std::span<const uint8_t> input, Bytes& output,
                size_t& consumed, std::string& error) {
    try {
        require(input.size() >= 18, "Truncated RNC header");
        require(be(input, 0, 4) == 0x524e4301, "Unsupported RNC format");
        size_t unpacked = be(input, 4, 4), packed = be(input, 8, 4);
        require(unpacked <= 64 * 1024 * 1024 && packed >= 2 && packed <= input.size() - 18,
                "Invalid RNC frame size");
        auto payload = input.subspan(18, packed);
        require(crc(payload) == be(input, 14, 2), "RNC packed checksum mismatch");
        Bits bits(payload);
        bits.read(2);
        Bytes result;
        result.reserve(unpacked);
        unsigned chunks = 0;
        while (result.size() < unpacked) {
            require(++chunks <= 255, "Too many RNC chunks");
            auto raw = table(bits), distance = table(bits), length = table(bits);
            auto runs = bits.read(16);
            require(runs > 0, "Empty RNC chunk");
            for (uint32_t run = 0; run < runs; ++run) {
                auto literal = value(raw, bits);
                require(literal <= unpacked - result.size(), "RNC literal exceeds output");
                if (literal) bits.literal(result, literal);
                if (run + 1 == runs) break;
                auto back = value(distance, bits) + 1;
                auto count = value(length, bits) + 2;
                require(back <= result.size() && count <= unpacked - result.size(), "Invalid RNC back reference");
                while (count--) result.push_back(result[result.size() - back]);
            }
        }
        require(crc(result) == be(input, 12, 2), "RNC unpacked checksum mismatch");
        output = std::move(result);
        consumed = 18 + packed;
        error.clear();
        return true;
    } catch (const std::exception& e) {
        error = e.what();
        return false;
    }
}
bool unpack_rnc_archive(std::span<const uint8_t> input, std::vector<RncRecord>& records,
                        std::string& error) {
    std::vector<RncRecord> parsed;
    size_t offset=0,total=0;
    while(offset<input.size()) {
        if(input.size()-offset==1 && input[offset]==0)break;
        if((offset&1) && input[offset]==0) {
            ++offset;
            if(offset==input.size())break;
        }
        Bytes decoded;size_t consumed=0;
        if(!unpack_rnc(input.subspan(offset),decoded,consumed,error))return false;
        if(parsed.size()>=1024 || decoded.size()>64*1024*1024-total) {
            error="RNC archive exceeds resource limits";return false;
        }
        total+=decoded.size();
        parsed.push_back({offset,std::move(decoded)});
        offset+=consumed;
    }
    if(parsed.empty()) {error="Empty RNC archive";return false;}
    records=std::move(parsed);error.clear();return true;
}

}
