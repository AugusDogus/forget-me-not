#include "actor_data.h"
#include "game/Animation.h"

#include <cmath>
#include <iostream>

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
} catch (const std::exception& error) {
    std::cerr << "ANM test failed. " << error.what() << '\n';
    return 1;
}
