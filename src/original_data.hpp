#pragma once
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string_view>
#include <type_traits>
#include <vector>

namespace pinkie {
// Imported data only. No original game bytes are compiled into this bank.
inline std::vector<uint8_t> original_data;
inline constexpr size_t original_image_size = 846280;
inline bool read_original_data(const std::filesystem::path& path,
                               std::vector<uint8_t>& result) {
    std::ifstream input(path, std::ios::binary | std::ios::ate);
    if (!input || input.tellg() != std::streamoff(original_image_size + 4)) return false;
    input.seekg(0);
    char magic[4];
    if (!input.read(magic, 4) || std::string_view(magic, 4) != "PKOD") return false;
    std::vector<uint8_t> parsed(original_image_size);
    if (!input.read(reinterpret_cast<char*>(parsed.data()), parsed.size())) return false;
    result = std::move(parsed);
    return true;
}
inline const uint8_t* original_bytes(size_t address, size_t count) {
    if (address > original_data.size() || count > original_data.size() - address)
        throw std::runtime_error("Original data unavailable: please import the ADF disks again");
    return original_data.data() + address;
}
struct OriginalBytes {
    size_t address, size;
    uint8_t operator[](size_t index) const {
        if (index >= size) throw std::out_of_range("Original data index");
        return original_bytes(address, size)[index];
    }
    operator const uint8_t*() const { return original_bytes(address, size); }
};
template<class T> struct OriginalValues {
    static_assert(std::is_integral_v<T>);
    size_t address, size;
    T operator[](size_t index) const {
        if (index >= size || size > original_image_size / sizeof(T))
            throw std::out_of_range("Original value index");
        const auto* bytes = original_bytes(address, size * sizeof(T)) + index * sizeof(T);
        std::make_unsigned_t<T> value = 0;
        for (size_t i = 0; i < sizeof(T); ++i) value = (value << 8) | bytes[i];
        return static_cast<T>(value);
    }
};
}
