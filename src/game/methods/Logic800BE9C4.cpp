#include "game/FrameEvents.h"
#include "game/Random.h"
#include "game/Field.h"
#ifdef AWL_HOST
#include "game/BirdRecord.h"
#include "game/SaveGame.h"
#endif

namespace {
#ifdef AWL_HOST
typedef BirdData Timers;
#else
struct Timers {
    u8 field00[0x108];
    GameTime longDeadline;
    GameTime shortDeadline;
};
#endif
} // namespace

extern "C" {
extern s32 lbl_80347388;
extern s32 lbl_8034738C;
extern s32 lbl_80347390;
extern s32 lbl_80347394;

void ScheduleBirdRestDeadlines(Timers* self) {
    GameClock* clock = gClock;
    self->shortDeadline = *clock;
    s32 minimum = lbl_80347388;
    s32 roll = minimum + NextRandom() % (lbl_8034738C - minimum + 1);
    self->shortDeadline.AddMinutes(roll + 60);

    self->longDeadline = *clock;
    s32 longMinimum = lbl_80347390;
    s32 longRoll = longMinimum + NextRandom() % (lbl_80347394 - longMinimum + 1);
    self->longDeadline.AddMinutes(longRoll + 300);
}

#ifdef AWL_HOST
void UnsetGameTime(GameTime*);
bool HasRooster(AnimalData*);
#else
void UnsetGameTime(void*);
s32 HasRooster(void*);
#endif
extern s32 lbl_80347398;
extern s32 lbl_8034739C;
extern s32 lbl_803473A0;
extern s32 lbl_803473A4;
extern s32 lbl_803473A8;
#ifdef AWL_HOST
s32 ChooseLaidEggItem(BirdData* self) {
    UnsetGameTime(&self->eggDeadline);
    if (self->count.value < self->count.maximum) {
        ++self->count.value;
    }
    if (HasRooster(&gSaveGame->animals)) {
#else
extern u8* gSaveGame;

s32 ChooseLaidEggItem(u8* self) {
    UnsetGameTime(self + 0x98);
    s32& count = Field<s32>(self, 0xA8);
    if (count < Field<s32>(self, 0xAC)) {
        ++count;
    }
    if (u8(HasRooster(gSaveGame + 0x27E60))) {
#endif
        s32 minimum = lbl_80347398;
        s32 roll = minimum + NextRandom() % (lbl_8034739C - minimum + 1);
        if (roll <= 30) {
            return 30;
        }
    }
#ifdef AWL_HOST
    s32 value = self->affection.value;
#else
    s32 value = Field<s32>(self, 0x74);
#endif
    if (value >= lbl_803473A0) {
#ifdef AWL_HOST
        s32 score = value + self->health.value - self->stress.value;
#else
        s32 score = value + Field<s32>(self, 0x8C) - Field<s32>(self, 0x80);
#endif
        s32 minimum = lbl_803473A4;
        s32 roll = minimum + NextRandom() % (lbl_803473A8 - minimum + 1);
        if (roll >= score / 1000) {
            return 29;
        }
    }
    return 28;
}
}

#ifndef AWL_HOST
namespace {
struct RepeatingTimer {
    u8 field00[0x98];
    GameTime deadline;
    u8 fieldA0[8];
    s32 count;
};
} // namespace
#endif

extern "C" {
extern s32 lbl_803473C8;
extern s32 lbl_803473CC;
extern s32 lbl_803473D0;

#ifdef AWL_HOST
void ScheduleHenEgg(BirdData* self) {
    self->eggDeadline = *gClock;
#else
void ScheduleHenEgg(RepeatingTimer* self) {
    self->deadline = *gClock;
#endif
    s32 minimum = lbl_803473CC;
    s32 roll = minimum + NextRandom() % (lbl_803473D0 - minimum + 1);
#ifdef AWL_HOST
    self->eggDeadline.AddMinutes(roll + (self->count.value * lbl_803473C8 + 10));
#else
    self->deadline.AddMinutes(roll + (self->count * lbl_803473C8 + 10));
#endif
}

extern s32 lbl_803473D4;
extern s32 lbl_803473D8;
extern s32 lbl_803473DC;

#ifdef AWL_HOST
u8 RollBirdIllness(const BirdData* self) {
#else
u8 RollBirdIllness(const void* self) {
#endif
    s32 minimum = lbl_803473D4;
    s32 roll = minimum + NextRandom() % (lbl_803473D8 - minimum + 1);
#ifdef AWL_HOST
    s32 threshold = self->health.value / lbl_803473DC;
#else
    s32 threshold = Field<s32>(self, 0x8C) / lbl_803473DC;
#endif
    if (roll >= threshold) {
        return 1;
    }
    return 0;
}
}
