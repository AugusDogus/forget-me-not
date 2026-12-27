#include "game/ActorSpeed.h"
#ifdef AWL_HOST
#include "game/PetController.h"
#include "game/SaveGame.h"
#include "game/Scene.h"
#endif
#include "dolphin/mtx.h"

#ifndef AWL_HOST
struct SoundPositions {
    u8 prefix[0x29C78];
    Vec positions[65];
};

struct CurrentRoom {
    u8 prefix[0x68];
    s32 room;
};

#endif

extern "C" {
s32 PlayPositionalSoundEffect(u8*, s32, const Vec*, s32, s32, u32*, f32);
extern u8* gSoundManager;
#ifndef AWL_HOST
extern SoundPositions* gSaveGame;
extern CurrentRoom* gSceneController;
#endif

void PlayPetMotionSound(VariantMotion* self) {
#ifdef AWL_HOST
    if (gSceneController->currentMode == self->status.room) {
#else
    if (gSceneController->room == self->status.room) {
#endif
        s32 index = self->id;
        PlayPositionalSoundEffect(gSoundManager, index == 0x2A ? 0xC6 : 0xC5, &gSaveGame->positions[index],
                    0x7F, 0, 0, 40.0f);
    }
}
}
