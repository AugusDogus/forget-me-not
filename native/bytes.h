#pragma once

#include <bit>
#include <cstddef>
#include <cstdint>
#include <span>
#include <stdexcept>
#include <string>

namespace awl {
using Bytes = std::span<const std::uint8_t>;

inline Bytes slice(Bytes data, std::size_t offset, std::size_t length) {
    if (offset > data.size() || length > data.size() - offset) {
        throw std::runtime_error("Cannot read " + std::to_string(length) + " bytes at offset " +
                                 std::to_string(offset) + " in a " + std::to_string(data.size()) +
                                 " byte resource. Check the disc image.");
    }
    return data.subspan(offset, length);
}

inline std::uint8_t byte(Bytes data, std::size_t offset) {
    return slice(data, offset, 1)[0];
}

inline std::uint16_t be16(Bytes data, std::size_t offset) {
    auto p = slice(data, offset, 2);
    return static_cast<std::uint16_t>((p[0] << 8) | p[1]);
}

inline std::int16_t bes16(Bytes data, std::size_t offset) {
    return std::bit_cast<std::int16_t>(be16(data, offset));
}

inline std::uint32_t be32(Bytes data, std::size_t offset) {
    auto p = slice(data, offset, 4);
    return (std::uint32_t(p[0]) << 24) | (p[1] << 16) | (p[2] << 8) | p[3];
}

inline float bef32(Bytes data, std::size_t offset) {
    return std::bit_cast<float>(be32(data, offset));
}
} // namespace awl
