#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/Random.h"
#include "game/Task.h"
#ifdef AWL_HOST
#include "game/AnimalData.h"
#include "game/AnimalMovement.h"
#endif

namespace {
struct Stat {
    s32 value;
    s32 maximum;
    s32 minimum;

    s32 Get() const {
        return value;
    }

    bool Empty() const {
        return value == minimum;
    }

    bool Full() const {
        return value == maximum;
    }

    void Increment() {
        if (value < maximum) {
            ++value;
        }
    }

    void Decrement() {
        if (minimum < value) {
            --value;
        }
    }

    void Add(s32 amount) {
        if (amount < 0) {
            if (minimum - amount <= value) {
                value += amount;
            } else {
                value = minimum;
            }
        } else {
            if (amount <= maximum - value) {
                value += amount;
            } else {
                value = maximum;
            }
        }
    }

    void Subtract(s32 amount) {
        if (amount < 0) {
            if (value <= maximum - amount) {
                value -= amount;
            } else {
                value = maximum;
            }
        } else {
            if (amount <= value - minimum) {
                value -= amount;
            } else {
                value = minimum;
            }
        }
    }

    void Set(s32 amount) {
        value = amount;
        if (value < minimum) {
            value = minimum;
        } else if (maximum < value) {
            value = maximum;
        }
    }

    void Reset() {
        value = minimum;
    }
};

#ifdef AWL_HOST
struct CompanionStats : AnimalRecord {
    AnimalMovement movement;
#else
struct Age {
    u32 ticks;
    virtual ~Age();
    virtual u32 Count(s32);
};

struct CompanionStats {
    s32 kind;
    s32 variant;
    s32 id;
    s32 sex;
    Age age;
    u8 field18[0x54];
#endif
    Stat stat6C;
    Stat stat78;
    Stat stat84;
    Stat stat90;
    Stat stat9C;
    Stat statA8;
    Stat statB4;
    u8 flagC0;
    u8 flagC1;
    u8 flagC2;
    u8 flagC3;
    Stat statC4;
    Stat statD0;
    Stat statDC;
#ifdef AWL_HOST
    GameTime timeE8;
#else
    u8 fieldE8[8];
#endif
    GameTime timer;
    GameTime deadline;
    GameTime lastInteraction;
    GameTime lastAction;
    Stat stat110;
    Stat stat11C;
    Stat stat128;
    Stat stat134;
    Stat stat140;
    Stat stat14C;
#ifdef AWL_HOST
    AnimalDate elapsed;
#else
    Age elapsed;
#endif

    Stat& Mutable110() {
        return stat110;
    }
};

inline s32 Draw(const s32& minimum, const s32& maximum) {
    return minimum + NextRandom() % (maximum - minimum + 1);
}
} // namespace

#ifdef AWL_HOST
#include "game/SaveGame.h"
#endif

extern "C" {
extern const s8 lbl_802502E0[];
#ifndef AWL_HOST
extern u8* gSaveGame;
#endif
extern s32 lbl_8034714C;
extern s32 lbl_80347150;
extern s32 lbl_80347154;
extern s32 lbl_80347158;
extern s32 lbl_8034715C;
extern s32 lbl_80347160;
extern s32 lbl_80347164;
extern s32 lbl_80347168;
extern s32 lbl_8034716C;
extern s32 lbl_80347170;
extern s32 lbl_80347174;
extern s32 lbl_80347178;
extern s32 lbl_8034717C;
extern s32 lbl_80347180;
extern s32 lbl_80347184;
extern s32 lbl_80347188;
extern s32 lbl_8034718C;
extern s32 lbl_80347190;
extern s32 lbl_80347194;
extern s32 lbl_80347198;
extern s32 lbl_8034719C;
extern s32 lbl_803471A0;
extern s32 lbl_803471A4;
extern s32 lbl_803471A8;
extern s32 lbl_803471AC;
extern s32 lbl_803471B0;
extern s32 lbl_803471B4;
extern s32 lbl_803471B8;
extern s32 lbl_803471BC;
extern s32 lbl_803471C0;
extern s32 lbl_803471C4;
void UnsetGameTime(GameTime*);
s32 GetAnimalWeatherStress(const s8*);
void ReduceCompanionCleanlinessInBarn(CompanionStats*);
void ScheduleCompanionDailyTimers(CompanionStats*);
void RestoreCompanionHealthFromAffection(CompanionStats*);
u8 RollCompanionIllnessRecovery(CompanionStats*);
u8 RollCompanionUntreatedIllnessAlert(CompanionStats*);
void UpdateSheepWoolGrade(CompanionStats*);
void MarkSheepWoolReady(CompanionStats*);

void UpdateCompanionMinuteStats(CompanionStats* self, u32 events, u8 resting, s32 room) {
    if (!self->flagC0) {
        self->stat9C.Decrement();
    }
    if (self->stat9C.Empty()) {
        self->stat78.Decrement();
    }
    if (resting) {
        if (room == 1 && (events & 0xC0)) {
            self->statDC.Increment();
        }
    } else {
        self->statDC.Increment();
    }
    if (self->statDC.Full()) {
        if (room == 1) {
            self->stat84.Add(GetAnimalWeatherStress(lbl_802502E0));
        } else {
            self->stat84.Increment();
        }
        self->statDC.Reset();
    }
    if (!self->statC4.Empty()) {
        self->statC4.Decrement();
    }
    if (self->stat90.Empty()) {
        self->stat78.Decrement();
    }
    if (self->stat84.Get() >= lbl_8034714C) {
        self->stat78.Decrement();
    }
    self->stat134.Subtract(lbl_80347150);
}

void UpdateCompanionNoonStats(CompanionStats* self, s32 room) {
    if (self->statA8.Empty() && self->stat9C.Empty()) {
        self->stat78.Subtract(lbl_80347154);
    }
    if (room == 7) {
#ifdef AWL_HOST
        if (self->stat90.Get() <= u32(gSaveGame->barn.feed.value)) {
#else
        if (self->stat90.Get() <= Field<u32>(gSaveGame, 0x123D4)) {
#endif
            self->stat90.Subtract(lbl_80347158);
        } else {
            ReduceCompanionCleanlinessInBarn(self);
        }
    } else {
        self->stat90.Subtract(lbl_8034715C);
    }
    self->statA8.Reset();
}

void UpdateCompanionMidnightStats(CompanionStats* self, s32 room) {
    ScheduleCompanionDailyTimers(self);
    if (self->statA8.Empty() && self->stat9C.Empty()) {
        self->stat78.Subtract(lbl_80347154);
    }
    if (room == 7) {
#ifdef AWL_HOST
        u32 limit = u32(gSaveGame->barn.feed.value);
#else
        u32 limit = Field<u32>(gSaveGame, 0x123D4);
#endif
        if (self->stat90.Get() <= limit) {
            self->stat90.Subtract(lbl_80347158);
        } else {
            // The original uses unsigned subtraction here even when the value exceeds the limit.
            u32 amount = (limit - self->stat90.Get()) / 4 + 5;
            if (amount <= self->stat90.Get() - self->stat90.minimum) {
                self->stat90.value -= amount;
            } else {
                self->stat90.Reset();
            }
        }
    } else {
        self->stat90.Subtract(lbl_8034715C);
    }
    self->statA8.Reset();

    if (self->stat110.Get() >= lbl_80347160) {
        self->Mutable110().Increment();
    }
    self->flagC0 = 0;
    self->statA8.Reset();
#ifdef AWL_HOST
    if (self->elapsed.Days(NULL) >= 10) {
#else
    if (self->elapsed.Count(0) >= 10) {
#endif
        MarkSheepWoolReady(self);
    }
    UpdateSheepWoolGrade(self);
}

void ScheduleCompanionDailyTimers(CompanionStats* self) {
    u32 first;
    u32 second;
    if (!self->flagC0) {
        first = Draw(lbl_80347164, lbl_80347168);
    } else {
        first = Draw(lbl_8034716C, lbl_80347170);
    }
    if (first >= 30) {
        second = Draw(lbl_80347174, lbl_80347178);
    } else {
        second = Draw(lbl_8034717C, lbl_80347180);
    }
    self->deadline.ticks = gClock->ticks;
    self->deadline.AddMinutes(first + 120);
    self->timer.ticks = gClock->ticks;
    self->timer.AddMinutes(second + 300);
}

void CheckCompanionIllnessAtRest(CompanionStats* self) {
    UnsetGameTime(&self->deadline);
    if (self->stat110.Empty()) {
        RestoreCompanionHealthFromAffection(self);
    }
    if (self->stat78.Get() < lbl_80347184 && self->stat110.Empty()) {
        if (Draw(lbl_80347188, lbl_8034718C) <= 20) {
            self->statC4.Set(Draw(lbl_80347190, lbl_80347194));
            self->flagC1 = 1;
        }
    }
    if (self->flagC2) {
        self->stat11C.Increment();
        self->flagC2 = 0;
    }
    if ((!self->stat11C.Empty() && RollCompanionIllnessRecovery(self)) || self->stat11C.Full()) {
        self->statC4.Set(Draw(lbl_80347198, lbl_8034719C));
        self->flagC1 = 0;
    }
#ifdef AWL_HOST
    if (!self->stat78.Empty() && self->birthday.Days(NULL) <= 40) {
#else
    if (!self->stat78.Empty() && self->age.Count(0) <= 40) {
#endif
        self->flagC3 = 0;
    }
    if (self->stat110.Get() >= lbl_803471A0 && self->stat11C.Empty() && RollCompanionUntreatedIllnessAlert(self)) {
#ifdef AWL_HOST
        gSaveGame->eventFlags.story[self->id - 45].Set();
#else
        Field<PriorityMask>(gSaveGame, 0x1207C)[self->id - 45].Set();
#endif
    }
    // The original resets the same timestamp twice.
    UnsetGameTime(&self->lastInteraction);
    UnsetGameTime(&self->lastInteraction);
}

u8 RollCompanionIllnessRecovery(CompanionStats* self) {
    s32 chance = 55 - lbl_803471A4 * self->stat110.value + self->stat6C.Get() / lbl_803471A8 +
                 lbl_803471AC * self->stat11C.value;
    if (Draw(lbl_803471B0, lbl_803471B4) <= chance) {
        return 1;
    }
    return 0;
}

u8 RollCompanionUntreatedIllnessAlert(CompanionStats* self) {
    s32 chance = Draw(lbl_803471B8, lbl_803471BC);
    chance += self->stat6C.Get() / lbl_803471C0;
    if (chance <= self->stat110.value * lbl_803471C4) {
        return 1;
    }
    return 0;
}
}
