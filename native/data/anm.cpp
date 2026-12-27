#include "data/formats.h"
#include "data/layout.h"

#include <bit>
#include <cmath>

namespace awl::data {

Buffer convertAnm(Bytes data) {
    const auto clip = record<AnimationClip>(data);
    if (clip.version != 0x00ac7472 || !clip.count || data.size() % 2) {
        throw std::runtime_error("Invalid ANM clip header or truncated key data");
    }
    const auto table = slice(data, Layout<AnimationClip>::size,
                             clip.count * Layout<AnimationSection>::size);
    const auto keys = Layout<AnimationClip>::size + table.size();
    const auto nativeKeys = sizeof(AnimationClip) + clip.count * sizeof(AnimationSection);
    Buffer image(nativeKeys + data.size() - keys);
    write(image, 0, clip);

    for (std::size_t i = 0; i < clip.count; ++i) {
        auto section = record<AnimationSection>(table, i * Layout<AnimationSection>::size);
        const auto from = reinterpret_cast<std::uintptr_t>(section.data);
        const auto flags = section.animated;
        // Retail streams use signed halfwords, step/linear vectors and one
        // spherical control quaternion per animated rotation key.
        if (section.format >> 4 != 3 || (flags | section.constant) & 0x14 ||
            (section.modes & 0x0a) || section.modes >> 4 != ((flags & 8) ? 7 : 0) ||
            !section.count || !std::isfinite(section.duration) || section.duration <= 0 ||
            from < keys || from % 2) {
            throw std::runtime_error("Invalid ANM track at index " + std::to_string(i));
        }
        const auto rotation = 2 * QuaternionSize(flags);
        const auto channels = [rotation](u8 mask) {
            return 6 * std::popcount(mask & 3u) + ((mask & 8) ? rotation : 0);
        };
        const auto stride = 2 + channels(flags) + ((flags & 8) ? rotation : 0);
        slice(data, from, channels(section.constant) + section.count * stride);
        section.data = reinterpret_cast<u8*>(nativeKeys + (from - keys));
        write(image, sizeof(AnimationClip) + i * sizeof(section), section);
    }
    for (auto pos = keys; pos < data.size(); pos += 2) {
        write(image, nativeKeys + (pos - keys), be16(data, pos));
    }
    return image;
}

} // namespace awl::data
