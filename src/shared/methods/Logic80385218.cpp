#ifdef AWL_HOST
#include "game/SaveGame.h"
#endif
#include "game/Scene.h"
#include "game/ScreenEffect.h"
#include "game/Field.h"
#include "wlp0/states/MiniObjectFacility.h"

struct FacilityEntry {
    s32 kind;
    s32 state;
    s32 argument;
};

extern "C" {
extern const FacilityEntry facilityInteractionConfigs[];

extern void* gSoundManager;
#ifndef AWL_HOST
extern u8* gSaveGame;
#endif
extern void* gDialogTask;
extern SceneController* gSceneController;
#ifdef AWL_HOST
void SchedulePlayerSleep(PlayerStatus*);
void ApplyPlayerSleep(PlayerStatus*);
bool IsEventMasterVolumeFading(const void*);

static inline bool IsFacilityWaiting() {
    return IsEventMasterVolumeFading(gSoundManager);
}
#else
void SchedulePlayerSleep(void*);
void ApplyPlayerSleep(void*);
s64 OSGetTime();

static inline s64 Milliseconds() {
    s64 now = OSGetTime();
    u32 busClock = *reinterpret_cast<volatile u32*>(0x800000F8);
    return now / ((busClock / 4) / 1000);
}

static inline bool IsFacilityWaiting() {
    bool waiting = true;
    void* controller = Field<void*>(gSoundManager, 0x4C);
    if (Milliseconds() - Field<s64>(controller, 0x3C8) > Field<u16>(controller, 0x3D0) &&
        Milliseconds() - Field<s64>(controller, 0x3D8) > Field<u16>(controller, 0x3E0)) {
        waiting = false;
    }
    return waiting;
}
#endif

s32 RequestMiniFacilityScene(MiniObjectFacility* self, StateEvent*) {
    if (gScreenEffects->fade.IsFading()) {
        return 0;
    }
    if (IsFacilityWaiting()) {
        return 0;
    }
    gSceneController->Request(facilityInteractionConfigs[FACILITY_KIND(self)].argument, false);
    return 0;
}

s32 ApplyMiniPlayerSleep(MiniObjectFacility*, StateEvent*) {
    if (gScreenEffects->fade.IsFading()) {
        return 0;
    }
    if (IsFacilityWaiting()) {
        return 0;
    }
#ifdef AWL_HOST
    PlayerStatus* data = &gSaveGame->player;
#else
    u8* data = gSaveGame + 0x11B80;
#endif
    SchedulePlayerSleep(data);
    ApplyPlayerSleep(data);

    s32 scene;
    switch (FacilityAnswer(gDialogTask)) {
    case 0:
        scene = 0x1E;
        break;
    default:
        scene = 0x1C;
        break;
    }
    gSceneController->Request(scene, false);
    return 0;
}
}
