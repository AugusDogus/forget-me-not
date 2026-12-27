#pragma once

#include "bytes.h"
#include "charPipeline/SKNControl.h"
#include "dolphin/arc.h"
#include "game/Agc.h"
#include "game/Animation.h"
#include "game/Clz.h"
#include "game/Collision.h"
#include "game/Gpl.h"
#include "game/Skeleton.h"
#include "game/SoundStream.h"

#include <cstring>
#include <type_traits>

namespace awl::data {

// The console stores unsigned file offsets in pointer fields. Widen them
// here and let the original unpack routines relocate them at the final address.
template<class T>
void readField(T& out, Bytes data, std::size_t at) {
    if constexpr (std::is_pointer_v<T>) {
        out = reinterpret_cast<T>(std::uintptr_t(be32(data, at)));
    } else if constexpr (std::is_array_v<T>) {
        for (auto& element : out) {
            readField(element, data, at);
            at += std::is_pointer_v<std::remove_extent_t<T>> ? sizeof(u32) : sizeof(element);
        }
    } else if constexpr (std::is_enum_v<T>) {
        const auto value = be32(data, at);
        if ((std::is_same_v<T, GXTexWrapMode> && value > GX_MIRROR) ||
            (std::is_same_v<T, GXTexFilter> && value > GX_LIN_MIP_LIN) ||
            (std::is_same_v<T, GXTlutFmt> && value > GX_TL_RGB5A3)) {
            throw std::runtime_error("Invalid texture mode at byte " + std::to_string(at));
        }
        out = static_cast<T>(value);
    } else if constexpr (sizeof(T) == 1) {
        out = static_cast<T>(byte(data, at));
    } else if constexpr (sizeof(T) == 2) {
        out = std::bit_cast<T>(be16(data, at));
    } else {
        out = std::bit_cast<T>(be32(data, at));
    }
}

template<class T> struct Layout;
#include "layout.inc"

template<class T>
T record(Bytes data, std::size_t at = 0) {
    T out{};
    Layout<T>::read(out, slice(data, at, Layout<T>::size));
    return out;
}

template<class T>
void write(std::span<std::uint8_t> data, std::size_t at, const T& value) {
    static_assert(std::is_trivially_copyable_v<T>);
    if (at > data.size() || sizeof(T) > data.size() - at) {
        throw std::runtime_error("Converted record extends past its host buffer");
    }
    std::memcpy(data.data() + at, &value, sizeof(T));
}

} // namespace awl::data
