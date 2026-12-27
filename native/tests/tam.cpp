#include "actor_data.h"
#include "game/DvdErrorScreen.h"
#include "game/FileManager.h"
#include "game/FrameEvents.h"
#include "game/ResidentSlots.h"
#include "game/ResourceArchive.h"
#include "sdk/aram.h"
#include "sdk/dvd.h"

#include <iostream>

extern "C" {
extern u32 lowArenaAllocationCount, highArenaAllocationCount;
extern FrameArchive *characterEyes, *characterMouth, *animalEyes, *animalMouth;
FrameArchive* RelocateFrameArchive(void*);
void LoadCommonFaceAnimations();
void ReleaseSharedFaceAnimations();
void InitializeCharacterFace(ResidentFace*, s32);
void SetMotionFaceAnimation(ResidentFace*, s32);
void SetLivestockEyeExpression(ResidentExpression*, s32, s32);
IndexTrack* SetIndexTrackTime(IndexTrack*, f32);
s32 SampleIndexTrack(IndexTrack*);
}

namespace {
using actor_test::check;

void checkExpressions() {
    LoadCommonFaceAnimations();
    check(characterEyes->count == 18 && characterMouth->count == 14 &&
              animalEyes->count == 10 && animalMouth->count == 10,
          "Incorrect shared expression count");
    ResidentExpression cow;
    SetLivestockEyeExpression(&cow, 1, 0);
    check(cow.animation.data == animalEyes->groups[1].tracks[0] &&
              SampleIndexTrack(&cow.animation) == 0, "The first cow did not bind its eye animation");
    SetIndexTrackTime(&cow.animation, 0.65f);
    check(SampleIndexTrack(&cow.animation) == 1, "The cow did not blink");
    SetIndexTrackTime(&cow.animation, 0.75f);
    check(SampleIndexTrack(&cow.animation) == 0, "The cow did not reopen its eyes");

    ResidentFace face;
    InitializeCharacterFace(&face, 0);
    auto* eyes = characterEyes->groups[9].tracks[0];
    auto* mouth = characterMouth->groups[11].tracks[0];
    check(face.eyes.data == eyes && face.mouth.data == mouth, "Incorrect starting player expression");
    ResourceArchive player;
    check(player.Load("boy_0.arc"), "Cannot load the player model archive");
    face.animation = RelocateFrameArchive(player.At(7));
    check(face.animation->count == 19 && face.animation->groups[0].count == 2,
          "Incorrect player face track layout");
    SetMotionFaceAnimation(&face, 0);
    SetIndexTrackTime(&face.eyes, 0.95f);
    SetIndexTrackTime(&face.mouth, 0.95f);
    check(SampleIndexTrack(&face.eyes) == 15 && SampleIndexTrack(&face.mouth) == 16,
          "Player eye or mouth keyframes changed");
    SetMotionFaceAnimation(&face, -1);
    check(face.eyes.data == eyes && face.mouth.data == mouth, "Player expression did not reset");
    ReleaseSharedFaceAnimations();
    check(!characterEyes && !characterMouth && !animalEyes && !animalMouth,
          "Shared face animations remained loaded");
}
} // namespace

int main(int argc, char** argv) try {
    check(argc == 2, "Pass the GYWEE9 ISO path");
    const awl::Disc disc(argv[1]);
    awl::dvd::mount(disc);
    DVDInit();
    ARInit(nullptr, 0);
    ARQInit();
    Memory::Initialize();
    DvdErrorScreen errors;
    FileManager files;
    GameClock clock;
    clock.Set(0, 0, 0, 0, 5, 0, 0);
    const auto low = lowArenaAllocationCount, high = highArenaAllocationCount;
    checkExpressions();
    check(lowArenaAllocationCount == low && highArenaAllocationCount == high,
          "Face animations retained arena allocations");

    const auto raw = disc.file("chanml_com_eye.tam");
    actor_test::reject(raw.first(raw.size() - 1), awl::data::convertTam, "Accepted truncated TAM keys");
    awl::data::Buffer bad(raw.begin(), raw.end());
    bad[12] = 0xff;
    actor_test::reject(bad, awl::data::convertTam, "Accepted a TAM group outside its file");
} catch (const std::exception& error) {
    std::cerr << "TAM test failed. " << error.what() << '\n';
    return 1;
}
