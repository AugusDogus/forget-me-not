#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <memory>

#include "charPipeline/SKNControl.h"
#include "game/ActorModel.h"
#include "game/Gpl.h"
#include "game/Skeleton.h"

static_assert(offsetof(Skeleton, bones) == (sizeof(void*) == 4 ? 32 : 48), "skeleton header");
static_assert(sizeof(SkeletonBone) == (sizeof(void*) == 4 ? 28 : 48), "bone layout");

static u32 readWord() {
    u32 value;
    assert(std::fread(&value, sizeof(value), 1, stdin) == 1);
    return value;
}

static std::unique_ptr<u8[]> readImage(u32 size) {
    std::unique_ptr<u8[]> data(new u8[size]);
    assert(std::fread(data.get(), 1, size, stdin) == size);
    return data;
}

// Rotate each unit axis directly with the original quaternion, then scale.
static void checkBind(const AnimationPose& pose, const Mtx m) {
    const auto& t = pose.transform;
    const double scale[] = {t.scale.x, t.scale.y, t.scale.z};
    const double translation[] = {t.translation.x, t.translation.y, t.translation.z};
    const double q[] = {t.rotation.x, t.rotation.y, t.rotation.z};
    const double w = t.rotation.w;
    const double length = q[0]*q[0] + q[1]*q[1] + q[2]*q[2] + w*w;
    for (int i = 0; i < 3; ++i) {
        assert(m[i][3] == translation[i]);
        for (int j = 0; j < 3; ++j) {
            double result = i == j ? 1.0 : 0.0;
            if (pose.flags & 4) {
                assert(length > 0);
                double cross = i == j ? 0 : (i == (j + 1) % 3 ? 1 : -1) * q[3 - i - j];
                result = (result * (2*w*w - length) + 2*q[i]*q[j] + 2*w*cross) / length;
            }
            if (pose.flags & 1) result *= scale[j];
            assert(std::fabs(m[i][j] - result) < 0.00001 * (1 + std::fabs(result)));
        }
    }
}

static void checkTree(const Skeleton& sk, const SkeletonBone* bone, const SkeletonBone* parent, u32& visited) {
    const SkeletonBone* previous = nullptr;
    while (bone) {
        assert(visited < sk.count && bone == &sk.bones[visited] && bone->index == visited);
        assert(bone->parent == parent && bone->previous == previous);
        ++visited;
        checkTree(sk, bone->child, bone, visited);
        previous = bone;
        bone = bone->next;
    }
}

void checkModel(Skeleton* sk, GplResource* handle);
void checkModelAnimation(ActorModel* model, AnimationBank* bank);

static u32 checkClips(Skeleton* sk, GplResource* handle) {
    ActorModel* model;
    if (handle && handle->skin) {
        CreateSkinnedModel(&model, sk, handle, nullptr);
    } else {
        CreateModel(&model, sk, handle, nullptr);
    }
    assert(model->flags == ActorModel::OwnStorage);
    u32 clips = readWord();
    for (u32 i = 0; i < clips; ++i) {
        auto data = readImage(readWord());
        auto bank = reinterpret_cast<AnimationBank*>(data.get())->Unpack();
        checkModelAnimation(model, bank);
        model->Player()->Reset();
    }
    ReleaseModel(&model);
    assert(!model);
    return clips;
}

void checkSkeletons() {
    assert(readWord() == sizeof(void*));
    unsigned files = readWord(), bones = 0, attached = 0, paired = 0, sections = 0;
    unsigned animated = 0, skinned = 0;
    for (u32 i = 0; i < files; ++i) {
        u32 size = readWord();
        auto data = readImage(size);
        std::unique_ptr<u8[]> original(new u8[size]);
        std::memcpy(original.get(), data.get(), size);
        Skeleton* sk = UnpackSkeleton(data.get());
        assert(sk->version == 0xFFFFFFFF && UnpackSkeleton(data.get()) == sk);
        assert(sk->root == sk->bones);
        u32 start = offsetof(Skeleton, bones) + sk->count * sizeof(SkeletonBone);
        u32 name = start + sk->count * sizeof(AnimationPose);
        assert(name < size && sk->paletteName == reinterpret_cast<char*>(data.get() + name));
        assert(*sk->paletteName && !std::strcmp(sk->paletteName, reinterpret_cast<char*>(original.get() + name)));
        u16* joints = sk->Attachments();
        if (sk->userDataSize) {
            assert(sk->userDataSize == 4 && joints == reinterpret_cast<u16*>(data.get() + size - 4));
            assert(joints[0] == 0 || joints[0] == 37 || joints[0] == 41 || joints[0] == 0xFFFF);
            assert(joints[1] == 0);
            ++attached;
        } else {
            assert(!joints);
        }
        u32 visited = 0;
        checkTree(*sk, sk->root, nullptr, visited);
        assert(visited == sk->count);
        bones += visited;
        for (u32 j = 0; j < sk->count; ++j) {
            u32 offset = start + j * sizeof(AnimationPose);
            assert(sk->bones[j].bind == reinterpret_cast<MtxPtr>(data.get() + offset));
            AnimationPose pose;
            std::memcpy(&pose, original.get() + offset, sizeof(pose));
            checkBind(pose, sk->bones[j].bind);
        }
        u32 length = readWord();
        if (!length) {
            checkModel(sk, nullptr);
            animated += checkClips(sk, nullptr);
            continue;
        }
        auto geometry = readImage(length);
        GeoPalette* palette = LoadGeoPalette(reinterpret_cast<GeoPalette*>(geometry.get()));
        u32 skinBytes = readWord();
        auto skin = skinBytes ? readImage(skinBytes) : nullptr;
        GplResource* handle;
        OpenGpl(&handle, palette, reinterpret_cast<SKNFile*>(skin.get()));
        assert(handle->HasSkin() == (skin != nullptr));
        skinned += skin != nullptr;
        ++paired;
        auto checkSection = [&](u16 index) {
            if (index != 0xFFFF) {
                assert(index < palette->count && palette->entries[index].section);
                ++sections;
            }
        };
        checkSection(sk->skinSection);
        for (u32 j = 0; j < sk->count; ++j) checkSection(sk->bones[j].section);
        checkModel(sk, handle);
        animated += checkClips(sk, handle);
        CloseGpl(&handle);
    }
    assert(animated == 2571 && skinned == 157);
    std::printf("Verified %u model and clip combinations, including %u skinned models\n", animated, skinned);
    assert(files == 380 && bones == 6915 && attached == 145 && paired == 161 && sections == 267);
    assert(std::fgetc(stdin) == EOF && std::feof(stdin));
    std::printf("Verified %u skeletons, %u bones and %u section references on %u paired models\n",
                files, bones, sections, paired);
}

void checkSkinPose(SKNFile* skin, Ptr output);

void checkSkins() {
    assert(readWord() == sizeof(void*));
    unsigned files = readWord(), singles = 0, doubles = 0, contributions = 0;
    for (u32 i = 0; i < files; ++i) {
        auto geometry = readImage(readWord());
        auto data = readImage(readWord());
        auto skin = reinterpret_cast<SKNFile*>(data.get());
        GplResource* handle;
        OpenGpl(&handle, reinterpret_cast<GeoPalette*>(geometry.get()), skin);
        assert(handle->skin == skin && skin->relocated == 0xFF && LoadSkin(skin) == skin);
        u32 bytes = readWord();
        assert(handle->skinBuffer && handle->skinSize == bytes);
        auto expected = readImage(bytes);
        std::unique_ptr<char[]> output(new char[bytes]());
        checkSkinPose(skin, output.get());
        assert(!std::memcmp(output.get(), expected.get(), bytes));
        for (u32 j = 0; j < skin->singleCount; ++j) singles += skin->singles[j].count;
        for (u32 j = 0; j < skin->doubleCount; ++j) doubles += skin->doubles[j].count;
        for (u32 j = 0; j < skin->accumulateCount; ++j) contributions += skin->accumulates[j].count;
        CloseGpl(&handle);
        assert(!handle);
    }
    assert(files == 161 && singles == 128409 && doubles == 76401 && contributions == 41268);
    assert(std::fgetc(stdin) == EOF && std::feof(stdin));
    std::printf("Verified %u skins with %u single, %u dual and %u accumulated transforms\n",
                files, singles, doubles, contributions);
}
