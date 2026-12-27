#include "data/formats.h"
#include "data/layout.h"

#include <algorithm>

namespace awl::data {
namespace {

std::size_t alignLine(std::size_t n) {
    return (n + 31) & ~std::size_t(31);
}

// Source arrays and indices live in the file. Destination offsets and
// clearBase address a separate GPL vertex buffer selected at draw time.
struct SkinImage {
    Bytes source;
    Buffer& image;
    std::size_t payload, delta;

    template<class T>
    void array(T*& field, std::size_t size) const {
        const auto pos = reinterpret_cast<std::uintptr_t>(field);
        if (pos < payload || pos % 32 || !size) {
            throw std::runtime_error("Invalid SKN array at byte " + std::to_string(pos));
        }
        // SKNControl copies the final partial line in full to locked cache.
        slice(source, pos, alignLine(size));
        if constexpr (!std::is_same_v<T, u8>) {
            for (std::size_t i = 0; i < size; i += 2) {
                write(image, pos + delta + i, be16(source, pos + i));
            }
        }
        field = reinterpret_cast<T*>(pos + delta);
    }

    template<class T>
    void groups(T*& field, u16 count, std::size_t from, std::size_t to) const {
        if (reinterpret_cast<std::uintptr_t>(field) != (count ? from : 0)) {
            throw std::runtime_error("Invalid SKN group table at byte " + std::to_string(from));
        }
        if (!count) return;
        field = reinterpret_cast<T*>(to);
        for (std::size_t i = 0; i < count; ++i) {
            auto group = record<T>(source, from + i * Layout<T>::size);
            std::size_t size = group.count * 12;
            if constexpr (!std::is_same_v<T, SKNAccList>) {
                if (group.offset > 8 || group.offset % 4) {
                    throw std::runtime_error("Invalid SKN vertex prefix");
                }
                size += group.offset;
            }
            constexpr auto capacity = std::is_same_v<T, SKN1List> ? 8192 : 4096;
            if (!group.count || size > capacity || reinterpret_cast<std::uintptr_t>(group.destination) % 32) {
                throw std::runtime_error("Invalid SKN cache transfer at group " + std::to_string(i));
            }
            array(group.source, size);
            if constexpr (std::is_same_v<T, SKN2List>) {
                array(group.weights, group.count * 2);
            } else if constexpr (std::is_same_v<T, SKNAccList>) {
                array(group.indices, group.count * 2);
                array(group.weights, group.count);
            }
            write(image, to + i * sizeof(T), group);
        }
    }
};
} // namespace

Buffer convertSkn(Bytes data) {
    auto skin = record<SKNFile>(data);
    if (skin.relocated || !skin.singleCount || skin.quantization > 14 ||
        skin.clearSize % 32 || bool(skin.flushIndices) != bool(skin.flushCount) ||
        skin.flushCount > data.size() / 2) {
        throw std::runtime_error("Invalid SKN quantization, group counts or cache ranges");
    }
    const auto singles = Layout<SKNFile>::size;
    const auto doubles = singles + skin.singleCount * Layout<SKN1List>::size;
    const auto accumulates = doubles + skin.doubleCount * Layout<SKN2List>::size;
    const auto payload = alignLine(accumulates + skin.accumulateCount * Layout<SKNAccList>::size);
    if (payload > data.size()) throw std::runtime_error("Truncated SKN group tables");

    const auto nativeSingles = sizeof(SKNFile);
    const auto nativeDoubles = nativeSingles + skin.singleCount * sizeof(SKN1List);
    const auto nativeAccumulates = nativeDoubles + skin.doubleCount * sizeof(SKN2List);
    const auto nativePayload = alignLine(nativeAccumulates + skin.accumulateCount * sizeof(SKNAccList));
    const auto delta = nativePayload - payload;
    Buffer image(data.size() + delta);
    std::copy(data.begin() + payload, data.end(), image.begin() + nativePayload);
    SkinImage view{data, image, payload, delta};
    view.groups(skin.singles, skin.singleCount, singles, nativeSingles);
    view.groups(skin.doubles, skin.doubleCount, doubles, nativeDoubles);
    view.groups(skin.accumulates, skin.accumulateCount, accumulates, nativeAccumulates);
    if (skin.flushCount) view.array(skin.flushIndices, skin.flushCount * 2);
    write(image, 0, skin);
    return image;
}

} // namespace awl::data
