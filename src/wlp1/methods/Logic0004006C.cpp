#include "game/Field.h"
#include "game/Frame.h"
#include "game/MapWorld.h"
#include "game/Virtual.h"
#include "game/Scene.h"

extern "C" void ReleaseDreamMovie(void* self) {
    if (Field<Polymorphic<0x10>*>(self, 0x18)) {
        gMapWorld->Release();
        SetFrameCallback(NULL);
        delete Field<Polymorphic<0x10>*>(self, 0x18);
        Field<Polymorphic<0x10>*>(self, 0x18) = NULL;
    }
}

extern "C" {
u8 GetConsoleMovieTransition(void*, void*);
u8 IsAlarmEnabled(const void*);
s32 PlaySoundEffect(u8*, s32, s32);
void PrepareChapterEnding(SceneController*);
u8 ReleaseSoundEffectVoice(void*);
void* FindNextSoundEffectVoice(void*, u16, void*);
extern u8 wakeTimeReached;
extern u32 padCopyStatus[];
extern u8* gSaveGame;
extern u8* gSoundManager;
extern SceneController* gSceneController;

void UpdateDreamSceneExit(void* self) {
    if (Field<u32>(self, 0x20) <= GetFrameCount() && wakeTimeReached) {
        SetFrameCallback(NULL);
        Field<u8>(Field<void*>(self, 0x18), 0xC2) = 1;
        if (!Field<u8>(self, 0x24)) {
            Field<u8>(self, 0x24) = 1;
            switch (Field<s32>(self, 0)) {
            case 0x1C:
            case 0x1E:
                if (IsAlarmEnabled(gSaveGame + 0x27DDC)) {
                    PlaySoundEffect(gSoundManager, 0xB5, 0);
                }
                break;
            }
        }
    }
    void* sound = FindNextSoundEffectVoice(Field<void*>(gSoundManager, 0x54), 0xB5, NULL);
    if (padCopyStatus[2] && sound) {
        ReleaseSoundEffectVoice(sound);
    }
    if (Field<u8>(self, 0x24) && GetConsoleMovieTransition(Field<void*>(self, 0x18), NULL) && !sound) {
        if (Field<u8>(self, 0x26)) {
            PrepareChapterEnding(gSceneController);
        } else {
            gSceneController->Return();
        }
    }
}

void ReleaseCardMenuGraphics();

void ReleaseDreamCardMenu(void* self) {
    if (Field<Polymorphic<0x10>*>(self, 0x1C)) {
        ReleaseCardMenuGraphics();
        delete Field<Polymorphic<0x10>*>(self, 0x1C);
        Field<Polymorphic<0x10>*>(self, 0x1C) = NULL;
    }
}
}
