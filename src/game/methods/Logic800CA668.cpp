#include "game/FrameEvents.h"
#include "game/Random.h"

#ifdef AWL_HOST
#include "game/LivestockRecord.h"
#endif

namespace {
#ifdef AWL_HOST
typedef Livestock Cow;
typedef AnimalDate Birthday;
#else
struct CowRange {
    s32 value, maximum, minimum;

    bool Empty() const {
        return value == minimum;
    }

    bool Full() const {
        return value == maximum;
    }

    void Add(s32 amount) {
        if (amount < 0) {
            if (minimum - amount <= value) {
                value += amount;
            } else {
                value = minimum;
            }
        } else if (amount <= maximum - value) {
            value += amount;
        } else {
            value = maximum;
        }
    }

    void Subtract(s32 amount) {
        if (amount < 0) {
            if (value <= maximum - amount) {
                value -= amount;
            } else {
                value = maximum;
            }
        } else if (amount <= value - minimum) {
            value -= amount;
        } else {
            value = minimum;
        }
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

    void Set(s32 amount) {
        value = amount;
        if (value < minimum) {
            value = minimum;
        } else if (maximum < value) {
            value = maximum;
        }
    }
};

struct Birthday : GameTime {
    virtual u32 Days(const GameTime*);
};

struct Cow {
    s32 kind, variant, id, sex;
    Birthday birthday;
    GameTime created;
    u8 data20[0x4C];
    s32 disposition;
    CowRange affection, health, stress;
    CowRange cleanliness, feed, stamina;
    GameTime fieldB8;
    GameTime lastPet, lastBrush;
    CowRange illness, treatment;
    CowRange stressTimer;
    CowRange statF4, annoyances, treats;
    u8 growthAge, maturityAge;
    GameTime pregnancy;
    u8 data124[0xC];
    CowRange trait;
    u8 data13C[0x28];
    CowRange grade;
    u8 fed, hungry, field172;
    u8 data173[0x11];
    u8 field184;
    CowRange countdown;
    GameTime field194;
    u8 petted, brushed;
    u8 data19E[2];
    u8 field1A0;
};
#endif

struct CowResponse {
    s32 motion, mode;
    u16 sound;
    s32 effect;
};

static inline s32 MilkBreed(s32 kind) {
    switch (kind) {
    default:
    case 1:
        return 0;
    case 7:
        return 1;
    case 13:
        return 2;
    case 19:
        return 3;
    }
}

static inline u32 Breed(s32 kind) {
    switch (kind) {
    default:
    case 0:
    case 1:
        return 0;
    case 6:
    case 7:
        return 1;
    case 12:
    case 13:
        return 2;
    case 18:
    case 19:
        return 3;
    }
}
} // namespace

extern "C" {
extern const u8 lbl_80250F48[4][8], lbl_80250F68[4][8];

extern const CowResponse cowResponses[10] = {
    {32, 0, 0xFFFF, 12},
    {20, 0, 0xFFFF, 12},
    {4, 0, 0xFFFF, 12},
    {24, 0, 0xCE, 12},
    {24, 0, 0xD2, 3},
    {29, 5, 0xFFFF, 10},
    {32, 0, 0xD2, 3},
    {10, 0, 0xD1, 1},
    {10, 0, 0xD1, 10},
    {22, 0, 0xD2, 3},
};

extern f32 lbl_803476C8;
extern s32 lbl_803476CC, lbl_803476D0, lbl_803476D4, lbl_803476D8;
extern s32 lbl_803476DC, lbl_803476E0;
u8 IsGameTimeUnset(const GameTime*);
s32 GetCowBrushDelayLimit(Cow*);
s32 GetSeasonalMilkQualityRate(Cow*);

s32 GetSeasonalMilkYieldRate(Cow* self) {
    GameClock* clock = gClock;
    s32 breed = MilkBreed(self->kind);
    return lbl_80250F48[breed][clock->HalfSeason()];
}

void UpdateCowMilkGrade(Cow* self) {
    s32 condition;
    s32 bonus = self->treats.Empty() ? 0 : 20;
    f32 factor = self->fed == 0 ? 0.8f : 1.0f;
    condition = self->health.value * lbl_803476C8;
    f32 base = bonus + GetSeasonalMilkQualityRate(self);
    f32 ratio = (16000.0f + condition) / 20000.0f;
    s32 score = factor * (base * ratio);
    if (score <= 40) {
        self->grade.Set(lbl_803476CC);
    } else if (score <= 80) {
        self->grade.Set(lbl_803476D0);
    } else if (score <= 110) {
        self->grade.Set(lbl_803476D4);
    } else {
        self->grade.Set(lbl_803476D8);
    }
}

s32 GetSeasonalMilkQualityRate(Cow* self) {
    GameClock* clock = gClock;
    s32 breed = MilkBreed(self->kind);
    return lbl_80250F68[breed][clock->HalfSeason()];
}

void ApplyPendingCowIllnessChange(Cow* self) {
    if (self->field184 && self->countdown.Empty() && self->illness.Empty()) {
        self->illness.Set(lbl_803476DC);
    } else if (!self->field184 && self->countdown.Empty() && !self->illness.Empty()) {
        self->health.Set(lbl_803476E0);
        self->stress.value = self->stress.minimum;
        self->illness.value = self->illness.minimum;
        self->treatment.value = self->treatment.minimum;
        self->field1A0 = 0;
    }
}

u8 IsCowNearCalving(Cow* self) {
    if (!IsGameTimeUnset(&self->pregnancy)) {
        GameTime remaining;
        if (self->pregnancy < *gClock) {
            return 1;
        }
        remaining = self->pregnancy - *gClock;
        if (remaining.TotalDays() < 6) {
            return 1;
        }
    }
    return 0;
}

u8 CanBrushingRelieveCowStress(Cow* self) {
    GameTime elapsed;
    elapsed = *gClock - self->lastBrush;
    s32 limit = GetCowBrushDelayLimit(self);
    u32 delay = NextRandom() % (limit + 1);
    if (elapsed.TotalMinutes() >= delay) {
        return 1;
    }
    return 0;
}

void SetCowResponseFromTable(Cow*, CowResponse*, s32);

s32 GetCowBreedIndex(Cow*, s32 kind) {
    return Breed(kind);
}

u8 IsCalfOldEnoughForFodder(Cow* self) {
    u32 days = self->growthAge >= 3 ? self->growthAge - 3 : 0;
    Birthday* birthday = &self->birthday;
    if (birthday->Days(NULL) >= days) {
        return 1;
    }
    return 0;
}
}

namespace {
struct CowTiming {
    u8 threshold;
    s8 high, low, first, third, second, other, field07;
    s16 base;
};
} // namespace

extern "C" {
extern const CowTiming petTiming = {200, 10, -20, -60, -20, -40, -20, 0, 360};
extern const CowTiming repeatPetTiming = {120, 10, -20, -50, -20, -30, -35, 0, 180};
extern const CowTiming brushTiming = {200, 0, -40, -80, -40, -55, -35, -20, 500};
extern const CowTiming repeatBrushTiming = {120, 0, -40, -70, -40, -45, -50, -20, 260};

extern s32 lbl_803476F8, lbl_803476FC;
}

static inline s32 TimeLimit(Cow* self, u8 first, u8 second, u8 third, u32 level,
                            const CowTiming& timing) {
    s32 modifier;
    if (!self->illness.Empty()) {
        if (level >= timing.threshold) {
            modifier = timing.high;
        } else {
            modifier = timing.low;
        }
    } else if (first) {
        modifier = timing.first;
    } else if (third) {
        modifier = timing.third;
    } else if (second) {
        modifier = timing.second;
    } else if (self->field172) {
        modifier = timing.other;
    } else {
        modifier = 0;
    }
    return timing.base + lbl_803476F8 * self->trait.value / 10 +
           lbl_803476FC * self->affection.value / 100 + modifier;
}

extern "C" s32 GetCowPettingTimeLimit(Cow* self, u8 first, u8 second, u8 third, u32 level) {
    return TimeLimit(self, first, second, third, level, petTiming);
}

extern "C" s32 GetRepeatCowPettingTimeLimit(Cow* self, u8 first, u8 second, u8 third, u32 level) {
    return TimeLimit(self, first, second, third, level, repeatPetTiming);
}

extern "C" s32 GetCowBrushingTimeLimit(Cow* self, u8 first, u8 second, u8 third, u32 level) {
    return TimeLimit(self, first, second, third, level, brushTiming);
}

extern "C" s32 GetRepeatCowBrushingTimeLimit(Cow* self, u8 first, u8 second, u8 third, u32 level) {
    return TimeLimit(self, first, second, third, level, repeatBrushTiming);
}

extern "C" {
extern const u8 lbl_80250E84[4][6], lbl_80250E9C[4][6], lbl_80250EB4[4][6], lbl_80250ECC[4][6];
extern const u8 lbl_80250EE4[2][6], lbl_80250EF0[2][6], lbl_80250EFC[2][6], lbl_80250F08[2][6];
extern s32 lbl_803476F0, lbl_803476F4;
extern s32 lbl_80347718, lbl_8034771C, lbl_80347720, lbl_80347724;
extern f32 lbl_80347728;
u8 IsCalfKind(s32);
}

static inline s32 RandomBetween(const s32& low, const s32& high) {
    return low + NextRandom() % (high - low + 1);
}

static inline s32 ChooseActivity(Cow* self, const u8 adult[][6], const u8 calf[][6], s32 rate,
                                 u32 first, u32 second, u32 third) {
    u8 ready = (*gClock > self->field194) != 0;
    if (!ready) {
        return 7;
    }
    self->field194 = *gClock;
    self->field194.AddMinutes(RandomBetween(lbl_803476F0, lbl_803476F4) + 10);
    if (IsCalfKind(self->kind)) {
        if (self->hungry) {
            return ChooseWeighted(calf[0], 6);
        }
        return ChooseWeighted(calf[1], 6);
    }

    s32 low = lbl_80347718;
    u32 roll = low + NextRandom() % (static_cast<u32>(10 - low) + 1);
    if (!self->illness.Empty()) {
        return ChooseWeighted(adult[0], 6);
    }
    if (self->hungry) {
        return ChooseWeighted(adult[1], 6);
    }
    if (self->stress.value >= lbl_8034771C) {
        s32 weight = self->stress.value * lbl_80347728;
        if (RandomBetween(lbl_80347720, lbl_80347724) <= (weight + 600) * rate / 1000) {
            return 0;
        }
        if (roll < first) {
            return 1;
        }
        if (roll < second) {
            return 2;
        }
        if (roll < third) {
            return 4;
        }
        return 3;
    }
    return ChooseWeighted(adult[3], 6);
}

extern "C" s32 ChooseWalkingCowActivity(Cow* self) {
    return ChooseActivity(self, lbl_80250E84, lbl_80250EE4, 80, 4, 8, 8);
}

extern "C" s32 ChooseIdleCowActivity(Cow* self) {
    return ChooseActivity(self, lbl_80250E9C, lbl_80250EF0, 70, 4, 7, 7);
}

extern "C" s32 ChooseAlternateIdleCowActivity(Cow* self) {
    return ChooseActivity(self, lbl_80250EB4, lbl_80250EFC, 60, 4, 8, 8);
}

extern "C" s32 ChooseRestingCowActivity(Cow* self) {
    return ChooseActivity(self, lbl_80250ECC, lbl_80250F08, 0, 0, 9, 10);
}

extern "C" {
extern s32 livestockAnnoyanceAffectionLoss, livestockRefusalAffectionLoss;
extern s32 lbl_80347700, lbl_80347704, lbl_80347708, lbl_8034770C;
void SelectLivestockAffectionReaction(Cow*, CowResponse*, s32);
}

static inline void Accept(Cow* self, CowResponse* response, s32 change) {
    self->affection.Add(change);
    self->statF4.value = self->statF4.maximum;
    SelectLivestockAffectionReaction(self, response, 6);
    response->effect = 0;
}

static inline void Refuse(Cow* self, CowResponse* response, s32 reason = 4) {
    if (reason == 4) {
        if (!self->illness.Empty()) {
            reason = 2;
        } else {
            reason = 0;
        }
    }
    SetCowResponseFromTable(self, response, 0);
    response->sound = 0xD2;
    switch (reason) {
    case 0:
    default:
        if (self->annoyances.Full()) {
            response->sound = 0xD2;
        } else {
            response->mode = 2;
            response->effect = 3;
            self->affection.Subtract(livestockAnnoyanceAffectionLoss);
            self->annoyances.Increment();
        }
        break;
    case 1:
        response->motion = 22;
        response->mode = 2;
        break;
    case 2:
        response->motion = 24;
        response->mode = 2;
        response->effect = 3;
        self->affection.Subtract(livestockRefusalAffectionLoss);
        self->annoyances.Increment();
        break;
    }
}

extern "C" void ResolveCowCareReaction(Cow* self, CowResponse* response, s32 change, s32 limit,
                            s32 repeatLimit, u8 timed) {
    SetCowResponseFromTable(self, response, 0);
    if (self->annoyances.Full() && RandomBetween(lbl_80347700, lbl_80347704) >= 5) {
        response->sound = 0xD1;
    } else if (!timed) {
        Accept(self, response, change);
    } else {
        GameTime elapsed;
        elapsed = *gClock - self->lastPet;
        if (elapsed.TotalMinutes() <= RandomBetween(lbl_80347708, limit)) {
            if (elapsed.TotalMinutes() <= RandomBetween(lbl_8034770C, repeatLimit)) {
                if (self->statF4.Empty()) {
                    if (elapsed.TotalMinutes() > 10) {
                        Refuse(self, response);
                    }
                } else {
                    self->statF4.Decrement();
                    SelectLivestockAffectionReaction(self, response, 0);
                }
            } else {
                SelectLivestockAffectionReaction(self, response, 0);
            }
        } else {
            Accept(self, response, change);
        }
    }
    self->lastPet = *gClock;
}

extern "C" void SetCowResponseFromTable(Cow*, CowResponse* response, s32 index) {
    *response = cowResponses[index];
}

extern "C" {
void* memcpy(void*, const void*, unsigned long);
extern const u8 calfDispositionWeights[4][3] = {
    {15, 35, 30},
    {25, 40, 15},
    {30, 30, 20},
    {25, 40, 15},
};

extern s32 lbl_8034772C, lbl_80347730, lbl_80347734, lbl_80347738, lbl_8034773C;
extern s32 lbl_80347740, lbl_80347744, lbl_80347748, lbl_8034774C, lbl_80347750, lbl_80347754;
extern const s32 lbl_8034AAF8;
}

static inline void SetCalfKind(Cow* self, s32 male, s32 female) {
    switch (self->sex) {
    case 0:
        self->kind = male;
        break;
    case 1:
        self->kind = female;
        break;
    }
}

extern "C" void RollCalfTraits(Cow* self, s32 mother, s32 father, s32 disposition) {
    if (RandomBetween(lbl_8034772C, lbl_80347730) <= 40) {
        self->sex = 0;
    } else {
        self->sex = 1;
    }
    u32 maternal = Breed(mother);
    u32 paternal = Breed(father);
    u32 breed;
    if (maternal == paternal) {
        breed = maternal;
    } else if (RandomBetween(lbl_80347734, lbl_80347738) <= 60) {
        breed = maternal;
    } else {
        breed = paternal;
    }
    u8 weights[3];
    memcpy(weights, calfDispositionWeights[breed], sizeof(weights));
    weights[disposition] += 20;
    self->disposition = ChooseWeighted(weights, 3);

    u8 delay = RandomBetween(lbl_8034773C, lbl_8034AAF8);
    self->growthAge = delay + 8;
    self->maturityAge = delay + 38;
    switch (self->disposition) {
    case 0:
    default:
        self->trait.Set(RandomBetween(lbl_80347740, lbl_80347744));
        break;
    case 1:
        self->trait.Set(RandomBetween(lbl_80347748, lbl_8034774C));
        break;
    case 2:
        self->trait.Set(RandomBetween(lbl_80347750, lbl_80347754));
        break;
    }
    switch (static_cast<s32>(breed)) {
    case 0:
        SetCalfKind(self, 4, 5);
        break;
    case 1:
        SetCalfKind(self, 10, 11);
        break;
    case 2:
        SetCalfKind(self, 16, 17);
        break;
    case 3:
        SetCalfKind(self, 22, 23);
        break;
    }
}
