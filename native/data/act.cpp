#include "data/formats.h"
#include "data/layout.h"

#include <algorithm>
#include <cmath>

namespace awl::data {

Buffer convertAct(Bytes data) {
    auto act = record<Skeleton>(data);
    constexpr auto header = Layout<Skeleton>::size;
    constexpr auto stride = Layout<SkeletonBone>::size;
    static_assert(sizeof(AnimationPose) == 52);
    const auto poses = header + act.count * stride;
    const auto name = poses + act.count * sizeof(AnimationPose);
    const auto attachment = reinterpret_cast<std::uintptr_t>(act.userData);
    if (act.version != 0x007b7960 || !act.count || reinterpret_cast<std::uintptr_t>(act.root) != header ||
        reinterpret_cast<std::uintptr_t>(act.paletteName) != name || name >= data.size() ||
        !std::memchr(data.data() + name, 0, data.size() - name) ||
        (act.userDataSize ? act.userDataSize != 4 || attachment < name || attachment % 2 ||
                                attachment != data.size() - 4 : attachment != 0)) {
        throw std::runtime_error("Invalid ACT hierarchy, palette name or attachment table");
    }
    const auto delta = sizeof(Skeleton) + act.count * sizeof(SkeletonBone) - poses;
    Buffer image(data.size() + delta);
    act.root = reinterpret_cast<SkeletonBone*>(sizeof(Skeleton));
    act.paletteName = reinterpret_cast<char*>(name + delta);
    if (attachment) act.userData = reinterpret_cast<u16*>(attachment + delta);
    write(image, 0, act);

    // FlattenBones visits child and next links recursively. Each bone must
    // have exactly one incoming link and children follow their parents.
    std::vector<bool> linked(act.count);
    linked[0] = true;
    for (std::size_t i = 0; i < act.count; ++i) {
        auto bone = record<SkeletonBone>(data, header + i * stride);
        const auto pose = poses + i * sizeof(AnimationPose);
        if (!linked[i] || bone.index != i || reinterpret_cast<std::uintptr_t>(bone.bind) != pose) {
            throw std::runtime_error("Invalid ACT bind pose or unreachable bone " + std::to_string(i));
        }
        auto link = [&](SkeletonBone*& field, bool forward) {
            if (!field) return;
            const auto pos = reinterpret_cast<std::uintptr_t>(field);
            const auto index = (pos - header) / stride;
            if (pos < header || pos >= poses || (pos - header) % stride ||
                (forward ? index <= i || linked[index] : index >= i)) {
                throw std::runtime_error("Invalid ACT link at bone " + std::to_string(i));
            }
            if (forward) linked[index] = true;
            field = reinterpret_cast<SkeletonBone*>(sizeof(Skeleton) + index * sizeof(SkeletonBone));
        };
        link(bone.previous, false);
        link(bone.parent, false);
        link(bone.next, true);
        link(bone.child, true);
        bone.bind = reinterpret_cast<MtxPtr>(pose + delta);
        write(image, sizeof(Skeleton) + i * sizeof(bone), bone);

        // UnpackSkeleton replaces this 52-byte pose in place with a matrix.
        const auto flags = byte(data, pose);
        if (flags != 8 && flags != 12 && flags != 13) {
            throw std::runtime_error("Unsupported ACT pose flags at bone " + std::to_string(i));
        }
        image[pose + delta] = flags;
        for (std::size_t j = 4; j < sizeof(AnimationPose); j += 4) {
            const auto value = bef32(data, pose + j);
            if (!std::isfinite(value)) throw std::runtime_error("Non-finite ACT bind pose");
            write(image, pose + delta + j, value);
        }
    }
    std::copy(data.begin() + name, data.end(), image.begin() + name + delta);
    if (attachment) {
        write(image, attachment + delta, be16(data, attachment));
        write(image, attachment + delta + 2, be16(data, attachment + 2));
    }
    return image;
}

} // namespace awl::data
