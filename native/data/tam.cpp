#include "data/formats.h"
#include "data/layout.h"
#include "game/FrameArchive.h"

#include <cmath>

namespace awl::data {

// TAM stores the groups, their arrays of track offsets, then the keyframes.
// Only the two pointer tables grow. RelocateFrameArchive fixes up their
// offsets once the file manager has placed the image in its final buffer.
Buffer convertTam(Bytes data) {
    const auto version = be32(data, 0);
    const auto count = be32(data, 4);
    if (version != 0xf4e1eeed || !count) throw std::runtime_error("Invalid TAM header");
    const auto groups = slice(data, 8, std::size_t(count) * 8);
    std::size_t tracks = 8 + groups.size();
    std::size_t keys = tracks;
    for (std::size_t i = 0; i < groups.size(); i += 8) {
        const auto n = be32(groups, i);
        if (!n || be32(groups, i + 4) != keys) {
            throw std::runtime_error("Invalid TAM track array in group " + std::to_string(i / 8));
        }
        keys += slice(data, keys, std::size_t(n) * 4).size();
    }

    static_assert(sizeof(IndexKey) == 8 && offsetof(FrameTrack, keys) == 8);
    constexpr auto groupStart = offsetof(FrameArchive, groups);
    const auto trackStart = groupStart + count * sizeof(FrameGroup);
    const auto keyStart = trackStart + (keys - tracks) / 4 * sizeof(FrameTrack*);
    Buffer image(keyStart + data.size() - keys);
    write(image, 0, version);
    write(image, 4, count);
    std::size_t dest = trackStart;
    for (std::size_t i = 0; i < count; ++i) {
        const auto n = be32(groups, i * 8);
        const FrameGroup group{n, reinterpret_cast<FrameTrack**>(dest)};
        write(image, groupStart + i * sizeof(FrameGroup), group);
        dest += n * sizeof(FrameTrack*);
    }
    for (std::size_t i = tracks; i < keys; i += 4) {
        const auto offset = be32(data, i);
        if (offset < keys || offset % 4) throw std::runtime_error("Invalid TAM keyframe offset");
        const auto n = be32(data, offset);
        const auto duration = bef32(data, std::size_t(offset) + 4);
        if (!n || !std::isfinite(duration) || duration < 0) {
            throw std::runtime_error("Invalid TAM track at byte " + std::to_string(offset));
        }
        const auto source = slice(data, std::size_t(offset) + 8, n * sizeof(IndexKey));
        const auto target = keyStart + (offset - keys);
        write(image, trackStart + (i - tracks) / 4 * sizeof(FrameTrack*), reinterpret_cast<FrameTrack*>(target));
        write(image, target, n);
        write(image, target + 4, duration);
        float previous = 0;
        for (std::size_t j = 0; j < source.size(); j += 8) {
            const auto time = bef32(source, j + 4);
            if (!std::isfinite(time) || (!j && time != 0) || time < previous || time > duration) {
                throw std::runtime_error("Invalid TAM key time at byte " + std::to_string(offset + 8 + j));
            }
            previous = time;
            write(image, target + 8 + j, be32(source, j));
            write(image, target + 12 + j, time);
        }
    }
    return image;
}

} // namespace awl::data
