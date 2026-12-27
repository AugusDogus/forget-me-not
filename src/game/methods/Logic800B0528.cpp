#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/Random.h"
#include "game/Virtual.h"

extern "C" u8 CanHandFeedHorse(const void* self, s32 kind) {
    s32 threshold = 850;
    s32 current = Field<s32>(self, 0xB4);
    if (kind == 3) {
        threshold = 400;
    }
    if (current <= threshold) {
        return 1;
    }
    return 0;
}

extern "C" {
extern u32 horseActionExtraMinutesMin;
extern u32 horseActionExtraMinutesMax;

void ScheduleHorseAction(u8* self) {
    Field<u32>(self, 0x10C) = gClock->ticks;
    u32 minimum = horseActionExtraMinutesMin;
    u32 minutes = minimum + NextRandom() % (horseActionExtraMinutesMax - minimum + 1);
    reinterpret_cast<GameTime*>(self + 0x10C)->AddMinutes(minutes + 10);
}

s32 IsFemaleAnimalKind(s32);
u8 IsSheepWoolReady(const void*);
u8 IsGoatMilkAvailable(void*);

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

extern s32 lbl_803471D0;
extern s32 lbl_803473AC;

s32 SelectGoatMilkItem(const void* self) {
    s32 result = 23;
    if (Field<s32>(self, 0x6C) >= lbl_803471D0) {
        result = 24;
    }
    return result;
}

s32 GetBirdStressMotionMode(const void* self) {
    s32 result = 3;
    if (Field<s32>(self, 0x80) < lbl_803473AC) {
        result = 0;
    }
    return result;
}

extern s32 lbl_80347234;
extern s32 lbl_80347238;

s32 GetSheepGoatLongPetDelayLimit(const void* self, u8 first, u8 second) {
    s32 adjustment;
    if (Field<s32>(self, 0x110) != Field<s32>(self, 0x118)) {
        adjustment = 25;
    } else if (first) {
        adjustment = -70;
    } else if (second) {
        adjustment = -45;
    } else {
        adjustment = -10;
    }
    return 500 - (adjustment + (lbl_80347234 * Field<s32>(self, 0x6C) / 100 - 10));
}

s32 GetSheepGoatShortPetDelayLimit(const void* self, u8 first, u8 second) {
    s32 adjustment;
    if (Field<s32>(self, 0x110) != Field<s32>(self, 0x118)) {
        adjustment = 25;
    } else if (first) {
        adjustment = -60;
    } else if (second) {
        adjustment = -35;
    } else {
        adjustment = -10;
    }
    return 260 - (adjustment + (lbl_80347238 * Field<s32>(self, 0x6C) / 100 - 10));
}

extern s32 lbl_803472E8;
extern s32 lbl_803472EC;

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
}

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

extern "C" {
void GetBirdAction(void*, void*, s32);
extern s32 lbl_80347304;
extern s32 lbl_803473F0;
extern s32 lbl_803473F4;
extern s32 lbl_80347404;
extern s32 lbl_80347788;
extern s32 lbl_80347790;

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
}

namespace {
template <int Offset> struct TimerOwner {
    u8 field00[Offset];
    GameTime deadline;

    void Schedule(const s32& minimum, const s32& maximum) {
        deadline = *gClock;
        s32 roll = minimum + NextRandom() % (maximum - minimum + 1);
        deadline.AddMinutes(roll + 10);
    }
};
} // namespace

extern "C" {
extern s32 lbl_80347318;
extern s32 lbl_8034731C;
extern s32 lbl_80347408;
extern s32 lbl_8034740C;
extern s32 lbl_803476F0;
extern s32 lbl_803476F4;

void ScheduleSheepGoatMotion(TimerOwner<0xE8>* self) {
    self->Schedule(lbl_80347318, lbl_8034731C);
}

void ScheduleBirdAction(TimerOwner<0x120>* self) {
    self->Schedule(lbl_80347408, lbl_8034740C);
}

void ScheduleCowAction(TimerOwner<0x194>* self) {
    self->Schedule(lbl_803476F0, lbl_803476F4);
}
}
