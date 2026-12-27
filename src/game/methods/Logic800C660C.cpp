#include "game/AnimalMovement.h"
#include "game/ActorSpeed.h"
#include "game/Directions.h"
#include "game/FrameEvents.h"
#include "game/Item.h"
#include "game/Field.h"
#include "game/Task.h"
#include "game/Random.h"
#include "game/LivestockRecord.h"

#ifdef AWL_HOST
#include "game/SaveGame.h"
#endif

extern "C" {
extern const s8 lbl_80250F14[];
#ifndef AWL_HOST
extern u8* gSaveGame;
#endif
extern s32 lbl_80347480;
extern s32 lbl_80347484;
extern s32 lbl_80347488;
extern s32 lbl_8034748C;
extern s32 lbl_80347490;
extern s32 lbl_803474E8;
extern s32 lbl_803474EC;
extern s32 lbl_803474F0;
extern s32 lbl_803474F4;
extern s32 lbl_803474F8;
extern s32 lbl_803474FC;
extern s32 lbl_80347500;
extern s32 lbl_80347504;
extern s32 lbl_80347508;
extern s32 lbl_8034750C;
extern s32 lbl_80347510;
extern s32 lbl_80347514;
extern s32 lbl_8034753C;
extern s32 lbl_80347540;
extern s32 lbl_80347544;
extern s32 lbl_80347548;
extern s32 livestockAnnoyanceAffectionLoss;
extern s32 livestockRefusalAffectionLoss;

u8 IsCalfKind(s32);
s32 IsFemaleAnimalKind(s32);
void UnsetGameTime(GameTime*);
s32 GetAnimalItemReaction(const ItemInfo**, s32);
s32 GetAnimalWeatherStress(const s8*);
void ReduceCowCleanlinessInBarn(Livestock*);
void RollLivestockHunger(Livestock*);
void UpdateCowMilkYield(Livestock*);
void UpdateCowMilkGrade(Livestock*);
u8 IsCowMilkingWindowOpen(Livestock*);
void ScheduleCowAction(Livestock*);
s32 GetCowPettingTimeLimit(Livestock*, u8, u8, u8, u32);
s32 GetRepeatCowPettingTimeLimit(Livestock*, u8, u8, u8, u32);
s32 GetCowBrushingTimeLimit(Livestock*, u8, u8, u8, u32);
s32 GetRepeatCowBrushingTimeLimit(Livestock*, u8, u8, u8, u32);
void ResolveCowCareReaction(Livestock*, LivestockAction*, s32, s32, s32, u8);
u8 CanBrushingRelieveCowStress(Livestock*);
void SetCowResponseFromTable(Livestock*, LivestockAction*, s32);
}

Livestock::Livestock(s32 type, s32 index)
    : AnimalRecord(type, 6, IsFemaleAnimalKind(type), index), disposition(1), affection(1000, 2000),
      health(10000, 20000), stress(0, 1000), cleanliness(100, 100), feed(500, 500),
      stamina(500, 500), illness(0, 10), treatment(0, 3), stressTimer(0, 10), statF4(0, 2),
      annoyances(0, 3), treats(0, 3), growthAge(8), maturityAge(38), trait(0, 100), milk(0, 600),
      stat158(0, 5), grade(0, 3), fed(0), hungry(0), field172(0), treated(0), specialFeed(0),
      milked(0), moved(0), naturalPregnancy(0), field184(0), countdown(0, 99), petted(0), brushed(0),
      field1A4(1), field1A8(0) {
    ConfigureAnimalWandering(&movement, 75, 15, 5, 5, 1.5f, 5.0f);
    movement.speed = ActorSpeed(type, ActorSpeed::Group).Get() / 30.0f;
    UnsetGameTime(&field194);
    UnsetGameTime(&nextMilking);
    UnsetGameTime(&lastPet);
    UnsetGameTime(&lastBrush);
    UnsetGameTime(&pregnancy);
    UnsetGameTime(&wakeTime);
    UnsetGameTime(&deadline);
    UnsetGameTime(&calving);
    calving.days = 0;
    CopyCurrentGameTime(&birthday);
    ScheduleCowAction(this);
}

bool Livestock::Sick() const {
    return !illness.Empty();
}

u32 AnimalTimer::Days(const GameTime* now) {
    return days + AnimalDate::Days(now);
}

extern "C" {
void UpdateLivestockMinuteStats(Livestock* self, u32 events, u8 resting, s32 room) {
    if (!self->fed) {
        self->feed.Decrement();
    }
    if (!self->countdown.Empty()) {
        self->countdown.Decrement();
    }
    if (!IsCalfKind(self->kind)) {
        if (resting) {
            if (room == 1 && (events & 0xC0)) {
                self->stressTimer.Increment();
            }
        } else {
            self->stressTimer.Increment();
        }
        if (self->stressTimer.Full()) {
            if (room == 1) {
                self->stress.Add(GetAnimalWeatherStress(lbl_80250F14));
            } else {
                self->stress.Increment();
            }
            self->stressTimer.Reset();
        }
        if (self->stress.value >= lbl_80347480) {
            self->health.Decrement();
        }
        self->stamina.Decrement();
        if (self->cleanliness.Empty()) {
            self->health.Decrement();
        }
        if (self->pregnancy < *gClock) {
#ifdef AWL_HOST
            gSaveGame->eventFlags.story[self->id - 29].Set();
#else
            Field<PriorityMask>(gSaveGame, 0x1207C)[self->id - 29].Set();
#endif
        }
        RollLivestockHunger(self);
    }
}

static inline s32 Roll(s32 minimum, const s32& maximum) {
    return minimum + NextRandom() % (maximum - minimum + 1);
}

void UpdateLivestockHalfDayStats(Livestock* self, s32 room) {
    if (self->feed.Empty() && self->treats.Empty()) {
        self->health.Subtract(lbl_80347484);
    }
    if (IsCalfKind(self->kind)) {
        self->fed = 0;
        self->treats.Reset();
        return;
    }
    if (IsCowMilkingWindowOpen(self) && !self->milked) {
        self->health.Subtract(lbl_80347488);
    }
    if (room == 7) {
#ifdef AWL_HOST
        if (u32(self->cleanliness.Get()) <= u32(gSaveGame->barn.feed.value)) {
#else
        if (u32(self->cleanliness.Get()) <= Field<u32>(gSaveGame, 0x123D4)) {
#endif
            self->cleanliness.Subtract(lbl_8034748C);
        } else {
            ReduceCowCleanlinessInBarn(self);
        }
    } else {
        self->cleanliness.Subtract(lbl_80347490);
    }
    UpdateCowMilkYield(self);
    UpdateCowMilkGrade(self);
    self->fed = 0;
    self->treats.Reset();
    self->milked = 0;
}

void HandFeedLivestock(Livestock* self, s32 kind) {
    if (IsCalfKind(self->kind)) {
        if (kind == 6) {
            self->specialFeed = 1;
        }
        self->affection.Add(lbl_803474E8);
        self->hungry = 0;
        self->fed = 1;
        self->feed.Fill();
    } else if (kind == 3) {
        self->affection.Add(lbl_803474EC);
        self->stress.Subtract(lbl_803474F0);
        self->hungry = 0;
        self->field172 = 0;
        self->fed = 1;
        self->feed.Fill();
        ResetAnimalMovement(&self->movement);
        self->stamina.Add(lbl_803474F4);
    } else {
        if (kind == 4) {
            if (self->treats.Full()) {
                self->health.Subtract(Roll(lbl_803474F8, lbl_803474FC));
            }
            self->treats.Increment();
        }
        self->affection.Add(lbl_80347500);
        self->stamina.Add(lbl_80347504);
    }
}

static inline void Brush(Livestock* self, LivestockAction* action, const s32& amount) {
    if (CanBrushingRelieveCowStress(self)) {
        self->stress.Subtract(amount);
        action->Set(24, 1, 0xCE, 6);
    } else {
        action->Set(24, 0, 0xD1, 12);
    }
}

void BrushLivestock(Livestock* self, LivestockAction* action) {
    Brush(self, action, lbl_80347508);
    self->lastBrush = *gClock;
}

void WashLivestock(Livestock* self, LivestockAction* action) {
    Brush(self, action, lbl_8034750C);
    self->cleanliness.Fill();
    self->lastBrush = *gClock;
}

void TreatLivestockIllness(Livestock* self, LivestockAction* action) {
    if (!self->illness.Empty()) {
        if (self->treated) {
            self->health.Subtract(lbl_80347510);
            action->Set(32, 11, 0xFFFF, 9);
        } else {
            self->treated = 1;
            action->Set(32, 11, 0xFFFF, 6);
        }
    } else {
        self->health.Subtract(lbl_80347514);
        action->Set(32, 11, 0xFFFF, 9);
    }
}

void ApplyLivestockTalkReaction(Livestock* self, LivestockAction* action, u8 flagA, u8 flagB, u8 flagC) {
    GameTime elapsed;
    elapsed = *gClock - self->lastPet;
    ResolveCowCareReaction(self, action, 10, GetCowPettingTimeLimit(self, flagA, flagB, flagC, elapsed.TotalMinutes()),
                GetRepeatCowPettingTimeLimit(self, flagA, flagB, flagC, elapsed.TotalMinutes()), self->petted);
    self->petted = 1;
}

void ApplyLivestockPetReaction(Livestock* self, LivestockAction* action, u8 flagA, u8 flagB, u8 flagC) {
    GameTime elapsed;
    elapsed = *gClock - self->lastPet;
    ResolveCowCareReaction(self, action, 15, GetCowBrushingTimeLimit(self, flagA, flagB, flagC, elapsed.TotalMinutes()),
                GetRepeatCowBrushingTimeLimit(self, flagA, flagB, flagC, elapsed.TotalMinutes()), self->brushed);
    self->brushed = 1;
}

void SelectLivestockAffectionReaction(Livestock* self, LivestockAction* action, s32 response) {
    if (response == 6) {
        if (IsCalfKind(self->kind)) {
            if (!self->illness.Empty()) {
                response = 4;
            } else if (self->affection.value < lbl_8034753C) {
                response = 0;
            } else {
                response = 1;
            }
        } else if (!self->illness.Empty()) {
            response = 4;
        } else if (self->affection.value < lbl_80347540) {
            response = 0;
        } else if (self->affection.value < lbl_80347544) {
            response = 1;
        } else if (self->affection.value < lbl_80347548) {
            response = 2;
        } else {
            response = 3;
        }
    }
    SetCowResponseFromTable(self, action, 0);
    switch (response) {
    default:
    case 0:
        action->Set(24, 1, 0xCE);
        break;
    case 1:
        action->Set(8, 1, 0xCE);
        break;
    case 2:
        action->Set(15, 1, 0xCE);
        break;
    case 3:
        action->Set(14, 1, 0xCE);
        break;
    case 4:
        action->Set(24, 2, 0xD2);
        break;
    }
}

void ApplyLivestockAnnoyanceReaction(Livestock* self, LivestockAction* action, s32 response) {
    if (response == 4) {
        if (!self->illness.Empty()) {
            response = 2;
        } else {
            response = 0;
        }
    }
    SetCowResponseFromTable(self, action, 0);
    action->sound = 0xD2;
    switch (response) {
    default:
    case 0:
        if (self->annoyances.Full()) {
            action->sound = 0xD2;
        } else {
            action->mode = 2;
            action->effect = 3;
            self->affection.Subtract(livestockAnnoyanceAffectionLoss);
            self->annoyances.Increment();
        }
        break;
    case 1:
        action->motion = 22;
        action->mode = 2;
        break;
    case 2:
        action->motion = 24;
        action->mode = 2;
        action->effect = 3;
        self->affection.Subtract(livestockRefusalAffectionLoss);
        self->annoyances.Increment();
        break;
    }
}

u8 HasLivestockItemReaction(const Livestock*, s32 id) {
    const ItemInfo* item = itemTable;
    item = &itemTable[id];
    switch (GetAnimalItemReaction(&item, 0)) {
    default:
        return 1;
    case 0:
    case 4:
        return 0;
    }
}
}
