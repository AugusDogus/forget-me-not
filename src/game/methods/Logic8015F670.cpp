#include "game/ActorSpeed.h"
#include "dolphin/mtx.h"

struct SoundPositions {
    u8 prefix[0x29C78];
    Vec positions[65];
};

struct CurrentRoom {
    u8 prefix[0x68];
    s32 room;
};

extern "C" {
s32 PlayPositionalSoundEffect(u8*, s32, const Vec*, s32, s32, s32, f32);
extern SoundPositions* gSaveGame;
extern u8* gSoundManager;
extern CurrentRoom* gSceneController;

void PlayPetMotionSound(VariantMotion* self) {
    if (gSceneController->room == self->field188) {
        s32 index = self->id;
        PlayPositionalSoundEffect(gSoundManager, index == 0x2A ? 0xC6 : 0xC5, &gSaveGame->positions[index],
                    0x7F, 0, 0, 40.0f);
    }
}
}
