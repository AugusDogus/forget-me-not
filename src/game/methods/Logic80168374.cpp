#include "game/ActorSpeed.h"
#include "dolphin/mtx.h"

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

extern "C" {
s32 PlayPositionalSoundEffect(u8*, s32, const Vec*, s32, s32, s32, f32);
extern SoundPositions* gSaveGame;
extern u8* gSoundManager;
extern CurrentRoom* gSceneController;

void PlayDogMotionSound(SimpleMotion* self) {
    s32 sound = 0xD4;
    if (self->id == 0x27) {
        sound = 0xD3;
    }
    if (gSceneController->room == self->fieldFC) {
        PlayPositionalSoundEffect(gSoundManager, sound,
                    gSaveGame->Position(static_cast<MotionActorId>(self->id)), 0x7F, 0, 0,
                    60.0f);
    }
}
}
