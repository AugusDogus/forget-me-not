#include "data/formats.h"
#include "data/layout.h"
#include "game/WorldLighting.h"

#include <cmath>
#include <cstddef>
#include <type_traits>

namespace awl::data {
namespace {

GXColor color(Bytes data, std::size_t at) {
    const auto rgba = slice(data, at, 4);
    return {rgba[0], rgba[1], rgba[2], rgba[3]};
}

float component(Bytes data, std::size_t at) {
    const auto value = bef32(data, at);
    if (!std::isfinite(value)) {
        throw std::runtime_error("Non-finite lighting value at byte " + std::to_string(at));
    }
    return value;
}

Vec vector(Bytes data, std::size_t at) {
    return {component(data, at), component(data, at + 4), component(data, at + 8)};
}

static_assert(sizeof(ColorKey) == 8 && sizeof(ScalarKey) == 36 && sizeof(RotationKey) == 20);

// The header grows on LP64. Key records retain their original strides and
// shared offsets until the game relocates the file at its final address.
struct Tracks {
    Bytes data;
    std::size_t first;
    Buffer image;

    Tracks(Bytes source, std::size_t header, std::size_t nativeHeader)
        : data(source), first(header) {
        slice(data, 0, header);
        image.resize(nativeHeader + data.size() - header);
    }

    template <class Key> typename KeyTrack<Key>::Data* channel(Bytes record, std::size_t at) {
        const auto from = be32(record, at);
        return from ? convert<Key>(from) : nullptr;
    }

    template <class Key> typename KeyTrack<Key>::Data* convert(std::size_t from) {
        if (from < first || from % 4) {
            throw std::runtime_error("Invalid lighting track offset " + std::to_string(from));
        }
        const auto count = be32(data, from);
        const auto duration = component(data, from + 4);
        constexpr std::size_t stride = sizeof(Key);
        const auto keys = slice(data, from + 8, count * stride);
        if (!count || duration < 0) {
            throw std::runtime_error("Invalid lighting track header at byte " + std::to_string(from));
        }
        const auto to = from + image.size() - data.size();
        write(image, to, count);
        write(image, to + 4, duration);
        float previous = 0;
        for (std::size_t i = 0; i < keys.size(); i += stride) {
            const auto key = from + 8 + i;
            const auto time = component(data, key + offsetof(Key, time));
            if ((!i && time != 0) || time < previous || time > duration) {
                throw std::runtime_error("Invalid lighting key time at byte " +
                                         std::to_string(key));
            }
            previous = time;
            if constexpr (std::is_same_v<Key, ColorKey>) write(image, to + 8 + i, color(keys, i));
            for (std::size_t j = std::is_same_v<Key, ColorKey> ? 4 : 0; j < stride; j += 4) {
                if (std::is_same_v<Key, ScalarKey> && j >= 8) {
                    write(image, to + 8 + i + j, be32(keys, i + j));
                } else {
                    write(image, to + 8 + i + j, component(data, key + j));
                }
            }
        }
        return reinterpret_cast<typename KeyTrack<Key>::Data*>(to);
    }
};

} // namespace

Buffer convertAmbient(Bytes data) {
    Tracks tracks(data, 8, sizeof(AmbientData));
    const AmbientData ambient{be32(data, 0), tracks.convert<ColorKey>(be32(data, 4))};
    write(tracks.image, 0, ambient);
    return std::move(tracks.image);
}

Buffer convertFog(Bytes data) {
    Tracks tracks(data, 20, sizeof(FogData));
    const auto mode = be32(data, 4);
    if (mode > 3) throw std::runtime_error("Invalid fog mode " + std::to_string(mode));
    const FogData fog{be32(data, 0), static_cast<s32>(mode),
                      tracks.convert<ScalarKey>(be32(data, 8)),
                      tracks.convert<ScalarKey>(be32(data, 12)), color(data, 16)};
    write(tracks.image, 0, fog);
    return std::move(tracks.image);
}

Buffer convertLightTable(Bytes data) {
    const LightTable table{be32(data, 0), be32(data, 4)};
    constexpr std::size_t stride = 76;
    Tracks tracks(data, 8 + table.count * stride, sizeof(table) + table.count * sizeof(LightData));
    write(tracks.image, 0, table);
    for (std::size_t i = 0; i < table.count; ++i) {
        const auto record = slice(data, 8 + i * stride, stride);
        const LightData light{
            record[0], record[1], {record[2], record[3]}, color(record, 4),
            component(record, 8), component(record, 12), component(record, 16),
            vector(record, 20), vector(record, 32),
            tracks.channel<ColorKey>(record, 44), tracks.channel<ScalarKey>(record, 48),
            tracks.channel<ScalarKey>(record, 52), tracks.channel<ScalarKey>(record, 56),
            tracks.channel<ScalarKey>(record, 60), tracks.channel<ScalarKey>(record, 64),
            tracks.channel<ScalarKey>(record, 68), tracks.channel<RotationKey>(record, 72)};
        write(tracks.image, sizeof(table) + i * sizeof(light), light);
    }
    return std::move(tracks.image);
}

} // namespace awl::data
