#include "dolphin/mtx.h"
#include "game/Field.h"
#include "game/Random.h"
#include "game/Weather.h"

struct SceneState;

extern u32 firstChangeHoursMin, firstChangeHoursMax;
extern u32 secondChangeHoursMin, secondChangeHoursMax;

struct ParticleGenerator;
struct WindParticle {
    ParticleGenerator* generator;
    bool infinite;
    Vec initialVelocity;
    s32 frame;
};

extern "C" {
void __destroy_arr(void*, void (*)(void*, s32), s32, s32);
GameTime* CopyCurrentGameTime(GameTime*);
void ConstructSceneState(SceneState*, s32);
void DestroyWindParticle(void*, s32);
extern s32 lbl_80298150[];
extern s32 lbl_80298168[];
extern s32 lbl_80298198[];
extern WindParticle lbl_802E908C[2];

SceneState* ConstructInitializationScene(SceneState* self) {
    ConstructSceneState(self, 0);
    Field<s32*>(self, 0x14) = lbl_80298150;
    return self;
}

SceneState* ConstructShutdownScene(SceneState* self) {
    ConstructSceneState(self, 1);
    Field<s32*>(self, 0x14) = lbl_80298168;
    return self;
}

SceneState* ConstructChapterTransitionScene(SceneState* self) {
    ConstructSceneState(self, 2);
    Field<s32*>(self, 0x14) = lbl_80298198;
    return self;
}

void ScheduleWeatherChangeTimes(Weather* self, s32) {
    CopyCurrentGameTime(&self->firstChangeTime);
    u32 firstMin = firstChangeHoursMin;
    self->firstChangeTime.AddHours(firstMin + NextRandom() % (firstChangeHoursMax - firstMin + 1));
    CopyCurrentGameTime(&self->secondChangeTime);
    u32 secondMin = secondChangeHoursMin;
    self->secondChangeTime.AddHours(secondMin + NextRandom() % (secondChangeHoursMax - secondMin + 1));
}

void DestroyWindParticleArray() {
    __destroy_arr(lbl_802E908C, &DestroyWindParticle, sizeof(WindParticle), 2);
}
}
