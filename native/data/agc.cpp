#include "data/formats.h"
#include "data/layout.h"

#include <algorithm>
#include <cmath>

namespace awl::data {
namespace {

// AGC uses 32-bit offsets even in memory. Keep them intact, including shared
// quad ranges, and read each record only from the immutable disc bytes.
struct Atlas {
    Bytes source;
    Buffer image;
    Buffer slots;

    template<class T, class Visit>
    void table(u32 at, u32 count, Visit visit) {
        static_assert(sizeof(T) == Layout<T>::size);
        if (!count || at < sizeof(AgcHeader) || at % 4) {
            throw std::runtime_error("Invalid AGC table at " + std::to_string(at));
        }
        slice(source, at, count * sizeof(T));
        for (std::size_t i = 0; i < count; ++i) {
            const auto pos = at + i * sizeof(T);
            auto words = std::span(slots).subspan(pos / 4, sizeof(T) / 4);
            if (words[0] == sizeof(T)) continue;
            if (std::any_of(words.begin(), words.end(), [](auto used) { return used != 0; })) {
                throw std::runtime_error("Overlapping AGC records at " + std::to_string(pos));
            }
            std::fill(words.begin(), words.end(), 1);
            words[0] = sizeof(T);
            const auto value = record<T>(source, pos);
            write(image, pos, value);
            visit(value);
        }
    }
};

} // namespace

Buffer convertAgc(Bytes data) {
    const auto header = record<AgcHeader>(data);
    Atlas atlas{data, Buffer(data.begin(), data.end()), Buffer(data.size() / 4)};
    write(atlas.image, 0, header);
    atlas.table<AgcRootData>(header.roots, header.rootCount, [&](const auto& root) {
        atlas.table<AgcGroupData>(root.groups, root.groupCount, [&](const auto& group) {
            if (!group.duration || ((group.flags & 0x8000) && (group.flags & 0xfffu) >= root.groupCount)) {
                throw std::runtime_error("Invalid AGC group duration or loop target");
            }
            atlas.table<AgcFrameData>(group.frames, group.frameCount, [&](const auto& frame) {
                atlas.table<AgcQuadData>(frame.quads, frame.quadCount, [](const auto& quad) {
                    if (!std::isfinite(quad.u0) || !std::isfinite(quad.v0) ||
                        !std::isfinite(quad.u1) || !std::isfinite(quad.v1)) {
                        throw std::runtime_error("Invalid AGC quad texture coordinates");
                    }
                });
            });
        });
    });
    return std::move(atlas.image);
}

} // namespace awl::data
