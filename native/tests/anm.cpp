#include "actor_data.h"
#include "game/Animation.h"
#include "game/Frame.h"
#include "game/PlayerActor.h"
#include "game/SaveGame.h"
#include "game/Scene.h"
#include "sdk/aram.h"
#include "sdk/boot.h"
#include "sdk/dvd.h"
#include "sdk/musyx.h"

#include <cmath>
#include <iostream>

void InitializeGame();
extern "C" {
extern EventTrack* animationTracks[];
void UpdateAnimationEvents(AnimationPlayer*);
decltype(sndAddEmitterEx) __real_sndAddEmitterEx;
}

// The icon's positional sound uses the same point as its sprite.
static const void* iconPosition;
extern "C" u32 __wrap_sndAddEmitterEx(void* emitter, void* position, void* direction, f32 distance,
                                      f32 compression, u32 flags, u16 effect, u16 group, u8 maximum,
                                      u8 minimum, void* room) {
    if (effect == 0xf1) iconPosition = position;
    return __real_sndAddEmitterEx(emitter, position, direction, distance, compression, flags, effect,
                                 group, maximum, minimum, room);
}

static void checkPlayerIcon(const awl::Disc& disc) {
    awl::dvd::mount(disc);
    ARInit(nullptr, 0);
    ARQInit();
    InitializeGame();
    SceneController scenes;
    SaveGame save;
    scenes.currentMode = 1;
    AwlCreateIconManager("anm", 1);
    AnimationPlayer motion{};
    motion.track = animationTracks[12];
    motion.current = 1;
    UpdateAnimationEvents(&motion);
    actor_test::check(iconPosition == &save.positions[0], "The animation icon did not follow the player");
    // Expire the two-second icon. Each frame advances at least 16 ms.
    for (int i = 0; i < 126; ++i) AdvanceFrame();
    gTasks->BeginUpdate(0);
    AwlDestroyIconManager();
}

int main(int argc, char** argv) try {
    using namespace actor_test;
    using awl::data::convertAnm;
    check(argc == 2, "Pass the GYWEE9 ISO path");
    const awl::Disc disc(argv[1]);
    auto image = awl::data::convert(disc.file("boy_0.anm.arc"), "boy_0.anm.arc").value();
    auto* bank = reinterpret_cast<AnimationBank*>(image.data())->Unpack();
    auto* first = bank->Clip(0, 0);
    check(first->count == 55 && first->Find(0)->duration == 59, "Wrong first player animation");
    auto* hip = first->Find(1);
    AnimationKey *a{}, *b{};
    check(hip->Stride() == 18 && hip->Interval(30, 0, &a, &b) && a->time == 0 && b->time == 30,
          "Quaternion track controls or signed frame numbers changed");
    auto* stream = hip->data;
    check(bank->Unpack()->Clip(0, 0)->Find(1)->data == stream, "ANM was relocated twice");
    Playback player{};
    player.Reset();
    player.SetClip(first, 0);
    AnimationPose pose{};
    check(player.Sample(1, &pose) && pose.transform.translation.x == 2286.0f / 16384 &&
              pose.transform.translation.z == -81.0f / 16384,
          "Signed constant translation did not survive track conversion");

    for (u16 i = 0; i < 126; ++i) {
        auto* clip = bank->Clip(0, i);
        player.SetClip(clip, 0);
        player.SetFraction(0.5f);
        for (u16 j = 0; j < clip->count; ++j) {
            check(player.Sample(clip->sections[j].node, &pose), "Missing player animation track");
            Mtx m;
            PoseMatrix(&pose, m);
            for (const auto& row : m) {
                for (auto value : row) check(std::isfinite(value), "Non-finite sampled pose");
            }
        }
    }
    const auto raw = disc.entry("boy_0.anm.arc", 1);
    reject(raw.first(1024), convertAnm, "Accepted truncated ANM keys");
    awl::data::Buffer bad(raw.begin(), raw.end());
    bad[8 + 12] = 0x40;
    reject(bad, convertAnm, "Accepted a float track as signed halfwords");
    checkPlayerIcon(disc);
} catch (const std::exception& error) {
    std::cerr << "ANM test failed. " << error.what() << '\n';
    return 1;
}
