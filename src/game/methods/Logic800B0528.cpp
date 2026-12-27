#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/Random.h"
#include "game/Virtual.h"
#ifdef AWL_HOST
#include "game/BirdRecord.h"
#include "game/CropLedger.h"
#include "game/Horse.h"
#include "game/LivestockRecord.h"
#endif

extern "C" u8 CanHandFeedHorse(const void* self, s32 kind) {
    s32 threshold = 850;
#ifdef AWL_HOST
    s32 current = static_cast<const Horse*>(self)->stamina.value;
#else
    s32 current = Field<s32>(self, 0xB4);
#endif
    if (kind == 3) {
        threshold = 400;
    }
    if (current <= threshold) {
        return 1;
    }
    return 0;
}

extern "C" {
#ifdef AWL_HOST
void ScheduleHorseAction(Horse* self) {
    self->SetDeadline(*gClock);
}
#else
extern u32 horseActionExtraMinutesMin;
extern u32 horseActionExtraMinutesMax;

void ScheduleHorseAction(u8* self) {
    Field<u32>(self, 0x10C) = gClock->ticks;
    u32 minimum = horseActionExtraMinutesMin;
    u32 minutes = minimum + NextRandom() % (horseActionExtraMinutesMax - minimum + 1);
    reinterpret_cast<GameTime*>(self + 0x10C)->AddMinutes(minutes + 10);
}
#endif

s32 IsFemaleAnimalKind(s32);
u8 IsSheepWoolReady(const void*);
#ifdef AWL_HOST
s32 IsGoatMilkAvailable(CompanionData*);
#else
u8 IsGoatMilkAvailable(void*);
#endif

#ifdef AWL_HOST
void GetSheepGoatInteraction(CompanionController* self, TargetId* result) {
    CompanionData* animal = self->animal;
    if (animal->kind == 24) {
        result->kind = 7;
        result->index = IsSheepWoolReady(animal) ? 0x48 : 0x49;
    } else {
        result->kind = 8;
        bool milk = IsFemaleAnimalKind(animal->kind) && IsGoatMilkAvailable(animal) && !animal->Sick();
        result->index = milk ? 0x4A : 0x4B;
    }
}
#else
void GetSheepGoatInteraction(void* self, s32* result) {
    typedef Method0<0x20, 8, u8> Target;
    Target* target = Field<Target*>(self, 0xD0);
    s32 kind = Field<s32>(target, 0);
    s32 group;
    s32 code;
    if (kind == 0x18) {
        group = 7;
        if (IsSheepWoolReady(target)) {
            code = 0x48;
        } else {
            code = 0x49;
        }
    } else {
        group = 8;
        if (!IsFemaleAnimalKind(kind) || !IsGoatMilkAvailable(Field<Target*>(self, 0xD0)) ||
            Field<Target*>(self, 0xD0)->Invoke()) {
            code = 0x4B;
        } else {
            code = 0x4A;
        }
    }
    result[0] = group;
    result[1] = code;
}
#endif

extern s32 lbl_803471D0;
extern s32 lbl_803473AC;

s32 SelectGoatMilkItem(const void* self) {
    s32 result = 23;
#ifdef AWL_HOST
    if (static_cast<const CompanionData*>(self)->affection.value >= lbl_803471D0) {
#else
    if (Field<s32>(self, 0x6C) >= lbl_803471D0) {
#endif
        result = 24;
    }
    return result;
}

s32 GetBirdStressMotionMode(const void* self) {
    s32 result = 3;
#ifdef AWL_HOST
    if (static_cast<const BirdData*>(self)->stress.value < lbl_803473AC) {
#else
    if (Field<s32>(self, 0x80) < lbl_803473AC) {
#endif
        result = 0;
    }
    return result;
}

extern s32 lbl_80347234;
extern s32 lbl_80347238;

s32 GetSheepGoatLongPetDelayLimit(const void* self, u8 first, u8 second) {
    s32 adjustment;
#ifdef AWL_HOST
    const CompanionData* animal = static_cast<const CompanionData*>(self);
    if (!animal->illness.Empty()) {
#else
    if (Field<s32>(self, 0x110) != Field<s32>(self, 0x118)) {
#endif
        adjustment = 25;
    } else if (first) {
        adjustment = -70;
    } else if (second) {
        adjustment = -45;
    } else {
        adjustment = -10;
    }
#ifdef AWL_HOST
    return 500 - (adjustment + (lbl_80347234 * animal->affection.value / 100 - 10));
#else
    return 500 - (adjustment + (lbl_80347234 * Field<s32>(self, 0x6C) / 100 - 10));
#endif
}

s32 GetSheepGoatShortPetDelayLimit(const void* self, u8 first, u8 second) {
    s32 adjustment;
#ifdef AWL_HOST
    const CompanionData* animal = static_cast<const CompanionData*>(self);
    if (!animal->illness.Empty()) {
#else
    if (Field<s32>(self, 0x110) != Field<s32>(self, 0x118)) {
#endif
        adjustment = 25;
    } else if (first) {
        adjustment = -60;
    } else if (second) {
        adjustment = -35;
    } else {
        adjustment = -10;
    }
#ifdef AWL_HOST
    return 260 - (adjustment + (lbl_80347238 * animal->affection.value / 100 - 10));
#else
    return 260 - (adjustment + (lbl_80347238 * Field<s32>(self, 0x6C) / 100 - 10));
#endif
}

extern s32 lbl_803472E8;
extern s32 lbl_803472EC;

#ifdef AWL_HOST
void RandomizeSheepGoatChaseDrive(CompanionData* self) {
    s32 minimum = lbl_803472E8;
    s32 roll = minimum + NextRandom() % (lbl_803472EC - minimum + 1);
    self->chaseDrive.Set(roll + 700);
}
#else
void RandomizeSheepGoatChaseDrive(void* self) {
    s32 minimum = lbl_803472E8;
    s32& value = Field<s32>(self, 0x134);
    s32 roll = minimum + NextRandom() % (lbl_803472EC - minimum + 1);
    value = roll + 700;

    if (value < Field<s32>(self, 0x13C)) {
        value = Field<s32>(self, 0x13C);
    } else if (Field<s32>(self, 0x138) < value) {
        value = Field<s32>(self, 0x138);
    }
}
#endif
}

#ifndef AWL_HOST
namespace {
struct BoundedValue {
    s32 value;
    s32 maximum;
    s32 minimum;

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
};
} // namespace
#endif

extern "C" {
void GetBirdAction(void*, void*, s32);
extern s32 lbl_80347304;
extern s32 lbl_803473F0;
extern s32 lbl_803473F4;
extern s32 lbl_80347404;
extern s32 lbl_80347788;
extern s32 lbl_80347790;

#ifdef AWL_HOST
void IncreaseSheepGoatChaseDrive(CompanionData* self) {
    self->chaseDrive.Set(self->chaseDrive.value + lbl_80347304);
}

void RecoverBirdHealthByStressLevel(BirdData* self) {
    s32 limit = self->stress.maximum;
    self->health.Set(self->health.value + (limit - self->stress.value) * 500 / limit);
}

void ApplyBirdPlacementReaction(BirdData* self, void* action) {
    self->field107 = 1;
    self->affection.Set(self->affection.value + lbl_803473F0);
    bool happy = self->variant == 2 || self->variant == 4
                     ? self->parentId == 0
                     : self->affection.value >= lbl_803473F4;
    GetBirdAction(self, action, happy ? 2 : 3);
}

void HandFeedBird(BirdData* self) {
    self->handFed = 1;
    self->feed.Set(self->feed.maximum);
    self->affection.Set(self->affection.value + lbl_80347404);
}

void DecayCropLedgerScoreAtMidnight(CropLedger* self, u32 flags) {
    if (flags & 0x10) {
        self->first.Subtract(lbl_80347788);
    }
}

void AddCropLedgerScore(CropLedger* self, s32 amount) {
    self->first.Add(amount);
    self->active = self->first.value >= lbl_80347790;
}
#else
void IncreaseSheepGoatChaseDrive(void* self) {
    Field<BoundedValue>(self, 0x134).Add(lbl_80347304);
}

void RecoverBirdHealthByStressLevel(void* self) {
    const BoundedValue& source = Field<BoundedValue>(self, 0x80);
    s32 limit = source.maximum;
    Field<BoundedValue>(self, 0x8C).Add((limit - source.value) * 500 / limit);
}

void ApplyBirdPlacementReaction(void* self, void* action) {
    Field<u8>(self, 0x107) = 1;
    BoundedValue& stat = Field<BoundedValue>(self, 0x74);
    stat.Add(lbl_803473F0);
    s32 type = Field<s32>(self, 4);
    if (type == 2 || type == 4) {
        if (Field<s32>(self, 0x6C) == 0) {
            GetBirdAction(self, action, 2);
        } else {
            GetBirdAction(self, action, 3);
        }
    } else if (stat.value >= lbl_803473F4) {
        GetBirdAction(self, action, 2);
    } else {
        GetBirdAction(self, action, 3);
    }
}

void HandFeedBird(void* self) {
    Field<u8>(self, 0x105) = 1;
    Field<s32>(self, 0xE4) = Field<s32>(self, 0xE8);
    Field<BoundedValue>(self, 0x74).Add(lbl_80347404);
}

void DecayCropLedgerScoreAtMidnight(void* self, u32 flags) {
    if (flags & 0x10) {
        Field<BoundedValue>(self, 0x74).Subtract(lbl_80347788);
    }
}

void AddCropLedgerScore(void* self, s32 amount) {
    BoundedValue& stat = Field<BoundedValue>(self, 0x74);
    stat.Add(amount);
    if (stat.value >= lbl_80347790) {
        Field<u8>(self, 0xA8) = 1;
    } else {
        Field<u8>(self, 0xA8) = 0;
    }
}
#endif
}

namespace {
#ifdef AWL_HOST
static inline void ScheduleAction(GameTime& deadline, s32 minimum, s32 maximum) {
    deadline = *gClock;
    s32 roll = minimum + NextRandom() % (maximum - minimum + 1);
    deadline.AddMinutes(roll + 10);
}
#else
template <int Offset> struct TimerOwner {
    u8 field00[Offset];
    GameTime deadline;

    void Schedule(const s32& minimum, const s32& maximum) {
        deadline = *gClock;
        s32 roll = minimum + NextRandom() % (maximum - minimum + 1);
        deadline.AddMinutes(roll + 10);
    }
};
#endif
} // namespace

extern "C" {
extern s32 lbl_80347318;
extern s32 lbl_8034731C;
extern s32 lbl_80347408;
extern s32 lbl_8034740C;
extern s32 lbl_803476F0;
extern s32 lbl_803476F4;

#ifdef AWL_HOST
void ScheduleSheepGoatMotion(CompanionData* self) {
    ScheduleAction(self->timeE8, lbl_80347318, lbl_8034731C);
}

void ScheduleBirdAction(BirdData* self) {
    ScheduleAction(self->nextAction, lbl_80347408, lbl_8034740C);
}

void ScheduleCowAction(Livestock* self) {
    ScheduleAction(self->field194, lbl_803476F0, lbl_803476F4);
}
#else
void ScheduleSheepGoatMotion(TimerOwner<0xE8>* self) {
    self->Schedule(lbl_80347318, lbl_8034731C);
}

void ScheduleBirdAction(TimerOwner<0x120>* self) {
    self->Schedule(lbl_80347408, lbl_8034740C);
}

void ScheduleCowAction(TimerOwner<0x194>* self) {
    self->Schedule(lbl_803476F0, lbl_803476F4);
}
#endif
}
