#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <memory>
#include <vector>

#include "dolphin/arc.h"
#include "game/Animation.h"
#include "game/Debug.h"
#include "game/DisplayCache.h"

static_assert(sizeof(AnimationPose) == 52, "pose layout");
static_assert(offsetof(AnimationClip, sections) == 8, "clip header");
static_assert(sizeof(AnimationSection) == (sizeof(void*) == 4 ? 16 : 24), "section layout");
#if __SIZEOF_POINTER__ == 4
static_assert(sizeof(Playback) == 28 && sizeof(KeyStream) == 32, "playback layout");
#endif

u8 __lower_map[256];
static void* archive;

void* LoadDisplayFile(const char* name) {
    assert(std::strcmp(name, "test.anm.arc") == 0);
    return archive;
}

void ReleaseDisplayFile(void* ptr) {
    assert(ptr == archive);
    archive = nullptr;
}

void* DisplayAlloc(u32 size, const char* label) {
    assert(size == sizeof(Playback) && std::strcmp(label, "AMDCreate") == 0);
    return new u8[size];
}

void GameDebugReport(const char*, int, const char*, ...) {
    assert(false);
}

static bool near(f32 a, f32 b) {
    return std::fabs(a - b) < 0.00001f;
}

static void checkPlayback() {
    Playback* player = nullptr;
    CreatePlayback(&player);
    assert(!player->HasClip() && !player->next && player->position == 0 && player->rate == 1);
    AnimationPose pose = {};
    pose.flags = 42;
    assert(!player->Sample(0, &pose) && pose.flags == 42);
    player->duration = 12.0f;
    player->SetLoop(1);
    assert(player->Looping());
    player->SetFraction(0.75f);
    player->SetRate(3);
    assert(!player->Advance() && player->position == 12);
    assert(player->Advance() && player->position == 3);
    player->SetRate(-3);
    assert(!player->Advance() && player->position == 0);
    assert(player->Advance() && player->position == 9);
    player->SetLoop(0);
    assert(!player->Looping());
    player->Rewind();
    assert(player->position == static_cast<f32>(12.0f - 0.0001f));
    player->SetRate(-20);
    assert(player->Advance() && player->position == 0);
    player->SetRate(30);
    assert(player->Advance() && player->position == static_cast<f32>(12.0f - 0.0001f));
    player->Rewind();
    player->SetLoop(1);
    assert(player->Advance() && player->position == 18); // one wrap per tick

    Playback second = {}, last = {}, copy = {};
    player->Link(&second, 0.5f);
    second.Link(&last, 0.25f);
    player->CopyTo(&copy);
    assert(copy.position == 18 && copy.loop && copy.rate == 30 && copy.duration == 12);
    assert(!copy.next && copy.weight == 0);
    player->Unlink();
    assert(!second.next && !player->next);
    DestroyPlayback(&player);
    assert(!player);
    DestroyPlayback(&player);
}

static void checkBank() {
    // A nested archive with a constant translation in each clip.
    struct Clip {
        u32 version;
        u16 count, field;
        AnimationSection track;
        s16 values[4];
    };
    struct Bank {
        ARCHeader header;
        ARCEntry entries[3];
        Clip clips[2];
    };
    struct Outer {
        ARCHeader header;
        ARCEntry entries[2];
        Bank inner;
    } storage = {};
    storage.header = {0x55AA382D, sizeof(ARCHeader), sizeof(storage.entries), offsetof(Outer, inner), {}};
    storage.entries[0] = {0x01000000, 0, 2};
    storage.entries[1] = {0, offsetof(Outer, inner), sizeof(Bank)};
    Bank& inner = storage.inner;
    inner.header = {0x55AA382D, sizeof(ARCHeader), sizeof(inner.entries), offsetof(Bank, clips), {}};
    inner.entries[0] = {0x01000000, 0, 3};
    for (u32 i = 0; i < 2; ++i) {
        inner.entries[i + 1] = {0, static_cast<u32>(offsetof(Bank, clips) + i * sizeof(Clip)), sizeof(Clip)};
        Clip& c = inner.clips[i];
        c.version = 0xAC7472;
        c.count = 1;
        c.track = {10, reinterpret_cast<u8*>(offsetof(Clip, values)), 1, 0, 0x31, 0, 0, 1};
        c.values[0] = i ? 12 : -4;
    }
    archive = &storage;
    AnimationBank* outer;
    LoadAnimation(&outer, "test.anm.arc");
    assert(outer->Unpack() == outer);
    AnimationBank* bank = reinterpret_cast<AnimationBank*>(outer->Clip(0, 0));
    assert(bank == reinterpret_cast<AnimationBank*>(&inner));
    Playback a = {}, b = {}, c = {};
    a.SetClip(bank->Clip(0, 0), 1.5f);
    b.SetClip(bank->Clip(0, 1), 0);
    c.SetClip(a.clip, 0);
    assert(a.HasClip() && a.duration == 10 && a.position == 1.5f && !a.Looping());
    assert(a.clip->sections[0].data == reinterpret_cast<u8*>(inner.clips[0].values));
    assert(b.clip->sections[0].data == reinterpret_cast<u8*>(inner.clips[1].values));
    AnimationPose pose = {};
    assert(!a.Sample(1, &pose));
    a.Link(&b, 0.25f);
    b.Link(&c, 0.5f);
    assert(a.Sample(0, &pose) && pose.flags == 8 && pose.transform.translation.x == -1);
    a.Unlink();
    assert(a.Sample(0x10000, &pose) && pose.transform.translation.x == -2);
    CloseAnimation(&outer);
    assert(!archive && !outer);
    CloseAnimation(&outer);
}

static void checkMath() {
    AnimationPose a = {}, b = {};
    a.SetScale(3, 5, 7);
    b.SetTranslation(8, 4, 2);
    a.Blend(&a, &b, 0.5f);
    assert(a.flags == 9 && a.transform.scale.z == 4 && a.transform.translation.x == 4);
    a.SetEuler(0, 0, 90);
    Mtx m;
    PoseMatrix(&a, m);
    assert(near(m[0][0], 0) && near(m[0][1], -3) && near(m[1][0], 2) && m[1][3] == 2);
    a.SetQuaternion(0, 0, 0, 1);
    assert(a.flags == 13);
    b.SetQuaternion(0, 0, 1, 0);
    a.Blend(&a, &b, 0.5f);
    assert(near(a.transform.rotation.z, std::sqrt(0.5f)) && near(a.transform.rotation.w, std::sqrt(0.5f)));
    PoseMatrix(&a, m);
    assert(near(m[0][0], 0) && near(m[0][1], -2) && near(m[1][0], 1.5f));
    b.SetMatrix(m);
    assert(b.flags == 16);
    Mtx copy;
    PoseMatrix(&b, copy);
    assert(std::memcmp(m, copy, sizeof(m)) == 0);
    PoseMatrix(nullptr, copy);
    assert(copy[0][0] == 1 && copy[1][1] == 1 && copy[2][2] == 1 && copy[0][3] == 0);
    const f32 p[] = {1, 2, 3}, q[] = {5, 6, 7}, zero[] = {0, 0, 0};
    f32 weights[4], out[3];
    MixBezier(p, q, zero, zero, out, 0.5f);
    assert(out[0] == 3 && out[1] == 4 && out[2] == 5);
    const f32 outgoing[] = {2, 0, -4}, incoming[] = {0, -2, 4};
    MixBezier(p, q, outgoing, incoming, out, 0.25f);
    assert(out[0] == 2.46875f && out[1] == 2.34375f && out[2] == 2.5f);
    HermiteWeights(weights, 0.5f);
    MixHermite(p, q, weights, zero, zero, out);
    assert(out[0] == 3 && out[1] == 4 && out[2] == 5);
    assert(EaseTime(0.75f, 0, 0) == 0.75f);
    assert(EaseTime(0.0f, 1, 1) == 0 && EaseTime(1.0f, 1, 1) == 1);
}

static u32 word() {
    u32 value;
    assert(std::fread(&value, sizeof(value), 1, stdin) == 1);
    return value;
}

static void checkPose(Playback& player, const AnimationSection& track, f32 time) {
    AnimationPose pose = {};
    player.position = time;
    assert(player.Sample(track.node, &pose));
    const u8 mask = track.constant | track.animated;
    const int expected = (mask & 1 ? 8 : 0) | (mask & 2 ? 1 : 0) | (mask & 8 ? 4 : 0);
    assert(pose.flags == expected);
    if (pose.flags & 4) {
        const Quaternion& q = pose.transform.rotation;
        assert(std::fabs(q.x*q.x + q.y*q.y + q.z*q.z + q.w*q.w - 1) < 0.002f);
        if (track.animated & 0x20) assert(q.x == 0);
        if (track.animated & 0x40) assert(q.y == 0);
        if (track.animated & 0x80) assert(q.z == 0);
    }
    Mtx out;
    PoseMatrix(&pose, out);
    for (const auto& row : out) {
        for (f32 value : row) assert(std::isfinite(value));
    }
}

static void checkDisc() {
    assert(word() == sizeof(void*));
    unsigned clips = word(), tracks = 0, keys = 0, repeated = 0;
    for (u32 i = 0; i < clips; ++i) {
        u32 size = word();
        std::unique_ptr<u8[]> data(new u8[size]);
        assert(std::fread(data.get(), 1, size, stdin) == size);
        AnimationBank* bank = reinterpret_cast<AnimationBank*>(data.get());
        assert(bank->Unpack() == bank && bank->version == 0xFFFFFFFF);
        AnimationClip* clip = bank->Unpack()->Clip(0, 42);
        assert(reinterpret_cast<u8*>(clip) == data.get() && clip->Find(0));
        Playback player = {};
        player.SetClip(clip, 0);
        tracks += clip->count;
        for (u32 j = 0; j < clip->count; ++j) {
            AnimationSection& track = clip->sections[j];
            assert(clip->Find(track.node) == &track);
            keys += track.count;
            const u32 offset = word(), constants = word(), values = word(), step = word();
            assert(track.data == data.get() + offset && track.Stride() == step && track.ValueBytes() == values);
            u8* start = track.data + constants;
            AnimationKey *a = nullptr, *b = nullptr;
            if (track.count == 1) {
                assert(!track.Interval(0, 0, &a, &b) && !a && !b);
                checkPose(player, track, 0);
                continue;
            }
            std::vector<s16> times;
            for (u32 k = 0; k < track.count; ++k) {
                times.push_back(reinterpret_cast<AnimationKey*>(start + k * step)->time);
            }
            assert(std::is_sorted(times.begin(), times.end()));
            repeated += std::adjacent_find(times.begin(), times.end()) != times.end();
            auto check = [&](f32 t) {
                auto it = std::lower_bound(times.begin() + 1, times.end() - 1, t);
                auto end = it - times.begin();
                assert(track.Interval(t, 0, &a, &b));
                assert(reinterpret_cast<u8*>(b) == start + end * step);
                assert(reinterpret_cast<u8*>(a) == start + (end - 1) * step);
                AnimationSample sample = {};
                sample.time = t;
                f32 span = times[end] - times[end - 1];
                f32 expected = span ? (t - times[end - 1]) / span : 0;
                assert(near(sample.Fraction(a, b), std::max(0.0f, std::min(1.0f, expected))));
                checkPose(player, track, t);
            };
            check(-1);
            check(times.back() + 1);
            for (u32 k = 0; k < track.count; ++k) {
                check(times[k]);
                if (k) check((times[k] + times[k - 1]) * 0.5f);
            }
        }
    }
    assert(clips == 1432 && tracks == 49824 && keys == 212826 && repeated == 604);
    assert(std::fgetc(stdin) == EOF && std::feof(stdin));
    std::printf("Verified %u clips, %u animation tracks and %u keys\n", clips, tracks, keys);
}

int main(int argc, char** argv) {
    if (argc == 2 && std::strcmp(argv[1], "--pointer-size") == 0) {
        std::printf("%zu\n", sizeof(void*));
    } else if (argc == 2 && std::strcmp(argv[1], "--disc") == 0) {
        checkDisc();
    } else {
        assert(argc == 1);
        checkPlayback();
        checkBank();
        checkMath();
    }
}
