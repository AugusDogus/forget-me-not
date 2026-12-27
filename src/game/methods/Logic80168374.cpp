#include "game/ActorSpeed.h"
#ifdef AWL_HOST
#include "game/MotionActor.h"
#include "game/SaveGame.h"
#include "game/Scene.h"
#include "game/SoundPlayback.h"
#endif
#include "dolphin/mtx.h"

#ifndef AWL_HOST
enum MotionActorId { LastActor = 64 };

struct SoundPositions {
    u8 prefix[0x29C78];
    Vec positions[LastActor + 1];

    Vec* Position(MotionActorId actor) {
        return &positions[actor];
    }
};

struct CurrentRoom {
    u8 prefix[0x68];
    s32 room;
};

#endif

extern "C" {
#ifdef AWL_HOST
s32 PlayPositionalSoundEffect(SoundManager*, u16, const Vec*, u8, u8, u32*, f32);
#else
s32 PlayPositionalSoundEffect(u8*, s32, const Vec*, s32, s32, s32, f32);
extern SoundPositions* gSaveGame;
extern u8* gSoundManager;
extern CurrentRoom* gSceneController;
#endif

void PlayDogMotionSound(SimpleMotion* self) {
    s32 sound = 0xD4;
    if (self->id == 0x27) {
        sound = 0xD3;
    }
#ifdef AWL_HOST
    if (gSceneController->currentMode == self->pose.room) {
        PlayPositionalSoundEffect(gSoundManager, sound, &gSaveGame->positions[self->id], 0x7F, 0, NULL, 60.0f);
#else
    if (gSceneController->room == self->pose.room) {
        PlayPositionalSoundEffect(gSoundManager, sound,
                    gSaveGame->Position(static_cast<MotionActorId>(self->id)), 0x7F, 0, 0,
                    60.0f);
#endif
    }
}
}
