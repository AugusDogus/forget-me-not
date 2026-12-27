#include "game/Barn.h"
#include "game/Field.h"
#include "game/Task.h"
#include "game/Random.h"
#include "game/LivestockRecord.h"

#ifdef AWL_HOST
#include "game/SaveGame.h"
#endif

extern "C" {
#ifdef AWL_HOST
Barn* GetEventBarn(void*);
#else
extern u8* gSaveGame;
#endif
extern s32 lbl_80347494;
extern s32 lbl_80347498;
extern s32 lbl_8034749C;
extern s32 lbl_803474A0;
extern s32 lbl_803474A4;
extern s32 lbl_803474A8;
extern s32 lbl_803474AC;
extern s32 lbl_803474B0;
extern s32 lbl_803474B4;
extern s32 lbl_803474B8;
extern s32 lbl_803474BC;
extern s32 lbl_803474C0;
extern s32 lbl_803474C4;
extern s32 lbl_803474C8;
extern s32 lbl_803474CC;
extern s32 lbl_803474D0;
extern s32 lbl_803474D4;
extern s32 lbl_803474D8;
extern s32 lbl_803474DC;
extern s32 lbl_803474E0;
extern s32 lbl_803474E4;

u8 IsCalfKind(s32);
void UnsetGameTime(GameTime*);
u8 IsGameTimeUnset(const GameTime*);
void ClearCowPregnancy(Livestock*);
u8 IsCowPregnant(Livestock*);
u32 GetCowPregnancyDays(Livestock*);
s32 CheckBarnOrderCapacity(s32);
void UpdateLivestockHalfDayStats(Livestock*, s32);

static inline s32 Roll(s32 minimum, const s32& maximum) {
    return minimum + NextRandom() % (maximum - minimum + 1);
}
}

extern "C" void UpdateLivestockAtMidnight(Livestock* self, s32 room) {
    UpdateLivestockHalfDayStats(self, room);
    if (!IsGameTimeUnset(&self->pregnancy) && GetCowPregnancyDays(self) >= 28) {
#ifdef AWL_HOST
        Barn& barn = *GetEventBarn(gSaveGame);
#else
        Barn& barn = Field<Barn>(gSaveGame, 0x123D0);
#endif
        if (!barn.Enabled(barn.Find(self->id))) {
#ifdef AWL_HOST
            gSaveGame->eventFlags.story[self->id - 4].Set();
#else
            Field<PriorityMask>(gSaveGame, 0x1207C)[self->id - 4].Set();
#endif
        }
    }
    if (!self->illness.Empty()) {
        self->illness.Increment();
    }
    if (self->treated) {
        self->treatment.Increment();
    }
    if (self->illness.Empty()) {
        s32 recovery = lbl_80347494 * self->affection.value * 100 / 170 - 352;
        recovery = recovery > 0 ? recovery : 0;
        self->health.Add(recovery);
    }

    s32 maximum;
    s32 penalty;
    s32 affinity;
    s32 treatment;
    s32 recoveryMin;
    s32 specialFeedMin;
    s32 regularFeedMin;
    if (self->health.value < lbl_80347498) {
        maximum = 60;
        if (self->specialFeed) {
            maximum = 100;
        }
        s32 illnessMin = lbl_8034749C;
        if (Roll(illnessMin, maximum) <= 20) {
            self->field184 = 1;
            s32 minimum = lbl_803474A0;
            self->countdown.Set(Roll(minimum, lbl_803474A4));
        }
    }

    if (self->treatment.Full()) {
        self->field184 = 0;
        s32 minimum = lbl_803474A8;
        self->countdown.Set(Roll(minimum, lbl_803474AC));
    } else if (self->treated) {
        s32 bonus;
        affinity = self->affection.value / lbl_803474BC;
        if (!self->specialFeed) {
            bonus = 0;
        } else {
            bonus = 10;
        }
        penalty = lbl_803474B8 * self->illness.value;
        treatment = lbl_803474C0 * self->treatment.value;
        if (Roll(lbl_803474B0, lbl_803474B4) <= 50 - penalty + affinity + treatment + bonus) {
            self->field184 = 0;
            recoveryMin = lbl_803474C4;
            self->countdown.Set(Roll(recoveryMin, lbl_803474C8));
        }
    }

    if (self->illness.value >= lbl_803474CC && self->treatment.Empty() &&
        !IsCalfKind(self->kind)) {
        s32 roll;
        if (self->specialFeed) {
            specialFeedMin = lbl_803474D0;
            roll = Roll(specialFeedMin, lbl_803474D4);
        } else {
            regularFeedMin = lbl_803474D8;
            roll = Roll(regularFeedMin, lbl_803474DC);
        }
        if (roll + self->affection.value / lbl_803474E0 <= self->illness.value * lbl_803474E4) {
#ifdef AWL_HOST
            gSaveGame->eventFlags.story[self->id - 45].Set();
#else
            Field<PriorityMask>(gSaveGame, 0x1207C)[self->id - 45].Set();
#endif
        }
    }

    if (IsCowPregnant(self) && !self->orderedPregnancy && GetCowPregnancyDays(self) <= 3 && CheckBarnOrderCapacity(self->id)) {
        ClearCowPregnancy(self);
    }
    self->fed = 0;
    self->treated = 0;
    self->treats.Reset();
    self->milked = 0;
    self->statF4.Reset();
    self->annoyances.Reset();
    UnsetGameTime(&self->lastPet);
    UnsetGameTime(&self->lastBrush);
}
