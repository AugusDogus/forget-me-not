#include "game/FrameEvents.h"
#include "game/Field.h"
#include "game/TextureBlocks.h"

#ifdef AWL_HOST
#include "game/LivestockRecord.h"
typedef Livestock CowData;
#else
namespace {
struct Stat {
    s32 value;
    s32 maximum;
    s32 minimum;

    void Set(s32 amount) {
        value = amount;
        if (value < minimum) {
            value = minimum;
        } else if (maximum < value) {
            value = maximum;
        }
    }

    bool Empty() const {
        return value == minimum;
    }
};

struct AnimalTimer : GameTime {
    s32 days;
};

struct CowData {
    s32 kind;
    u8 field04[0x7C - 4];
    Stat health;
    Stat stress;
    Stat cleanliness;
    Stat feed;
    Stat stamina;
    GameTime nextMilking;
    GameTime lastPet;
    GameTime lastBrush;
    Stat illness;
    Stat treatment;
    Stat stressTimer;
    Stat statF4;
    Stat annoyances;
    Stat treats;
    u8 field118;
    u8 field119;
    GameTime pregnancy;
    AnimalTimer calving;
    Stat trait;
    GameTime wakeTime;
    GameTime deadline;
    Stat milk;
    Stat stat158;
    Stat grade;
    u8 fed;
    u8 hungry;
    u8 field172;
    u8 treated;
    u8 specialFeed;

    s32 Breed() const {
        switch (kind) {
        case 0:
        case 1:
        default:
            return 0;
        case 7:
            return 1;
        case 13:
            return 2;
        case 19:
            return 3;
        }
    }
};
} // namespace
#endif

static const f32 cowOrigin[3] = {0.0f, 0.0f, 0.0f};

// The suffix is the stress rate passed to ChooseActivity for each pair.
static const u8 adultWeights80[4][6] = {
    {0, 0, 100, 0, 0, 0},
    {100, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0},
    {40, 25, 20, 15, 0, 0},
};

static const u8 adultWeights70[4][6] = {
    {0, 0, 100, 0, 0, 0},
    {100, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0},
    {25, 25, 20, 25, 5, 0},
};

static const u8 adultWeights60[4][6] = {
    {0, 0, 90, 5, 5, 0},
    {100, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0},
    {10, 20, 45, 20, 5, 0},
};

static const u8 adultWeights0[4][6] = {
    {0, 0, 90, 0, 10, 0},
    {0, 0, 100, 0, 0, 0},
    {0, 0, 0, 0, 0, 0},
    {0, 0, 90, 0, 10, 0},
};

static const u8 calfWeights80[2][6] = {
    {45, 20, 10, 25, 0, 0},
    {45, 20, 25, 10, 0, 0},
};

static const u8 calfWeights70[2][6] = {
    {40, 20, 10, 30, 0, 0},
    {25, 20, 25, 25, 5, 0},
};

static const u8 calfWeights60[2][6] = {
    {35, 25, 20, 20, 0, 0},
    {15, 20, 40, 15, 10, 0},
};

static const u8 calfWeights0[2][6] = {
    {0, 0, 100, 0, 0, 0},
    {0, 0, 90, 0, 10, 0},
};

static const s8 stressChanges[8][3] = {{-4, 3, 4}, {-3, 2, 3}, {-2, 1, 2}, {-3, 1, 2},
                                       {-4, 2, 3}, {-5, 3, 4}, {-4, 3, 5}, {-4, 4, 6}};

static const u8 lactationRates[4][7] = {{255, 220, 170, 110, 50, 20, 10},
                                        {170, 145, 110, 70, 30, 10, 0},
                                        {170, 145, 110, 70, 30, 10, 0},
                                        {190, 160, 125, 80, 35, 15, 5}};

static const u8 productionRates[4][8] = {{48, 32, 20, 24, 40, 64, 80, 64},
                                         {32, 28, 24, 28, 30, 36, 46, 40},
                                         {32, 24, 20, 24, 30, 36, 42, 36},
                                         {34, 32, 26, 30, 36, 42, 50, 48}};

static const u8 qualityRates[4][8] = {{85, 80, 75, 70, 80, 85, 90, 85},
                                      {85, 80, 75, 70, 80, 85, 90, 85},
                                      {85, 80, 75, 70, 80, 85, 90, 85},
                                      {85, 80, 75, 70, 80, 85, 90, 85}};

extern "C" {
extern f32 lbl_803476C4;
extern f32 lbl_803476C8;
extern s32 lbl_803476CC;
extern s32 lbl_803476D0;
extern s32 lbl_803476D4;
extern s32 lbl_803476D8;

#ifndef AWL_HOST
void CopyCurrentGameTime(GameTime*);
#endif
bool IsGameTimeUnset(const GameTime*);
}

static inline s32 Lactation(const CowData* cow) {
    // The timestamp check and elapsed-time calculation address the timer separately.
#ifdef AWL_HOST
    if (IsGameTimeUnset(&cow->calving)) {
#else
    if (IsGameTimeUnset(&Field<AnimalTimer>(cow, 0x124))) {
#endif
        return 0;
    }
    GameTime elapsed;
    elapsed = *gClock - cow->calving;
    elapsed.ticks += cow->calving.days * 864000;
    s32 stage;
    if (elapsed.TotalDays() <= 11) {
        stage = 0;
    } else if (elapsed.TotalDays() <= 16) {
        stage = 1;
    } else if (elapsed.TotalDays() <= 21) {
        stage = 2;
    } else if (elapsed.TotalDays() <= 26) {
        stage = 3;
    } else if (elapsed.TotalDays() <= 31) {
        stage = 4;
    } else if (elapsed.TotalDays() <= 36) {
        stage = 5;
    } else {
        stage = 6;
    }
    return lactationRates[cow->Breed()][stage];
}

static inline void SetQuality(CowData* cow) {
    s32 bonus = cow->treats.Empty() ? 0 : 20;
    f32 scale = !cow->fed ? 0.8f : 1.0f;
    GameClock* clock = gClock;
    s32 quality = qualityRates[cow->Breed()][clock->HalfSeason()];
    s32 health = (s32)(cow->health.value * lbl_803476C8);
    s32 sum = bonus + quality;
    s32 value = scale * (sum * ((16000.0f + health) / 20000.0f));
    if (value <= 40) {
        cow->grade.Set(lbl_803476CC);
    } else if (value <= 80) {
        cow->grade.Set(lbl_803476D0);
    } else if (value <= 110) {
        cow->grade.Set(lbl_803476D4);
    } else {
        cow->grade.Set(lbl_803476D8);
    }
}

extern "C" void InitializeStarterCowMilk(CowData* cow) {
    CopyCurrentGameTime(&cow->calving);
    cow->calving.days = 8;
    cow->specialFeed = 1;
    cow->nextMilking = *gClock;

    s32 bonus = cow->treats.Empty() ? 0 : 80;
    f32 scale = !cow->fed ? 0.5f : 1.0f;
    s32 health = (s32)(cow->health.value * lbl_803476C4);
    GameClock* clock = gClock;
    s32 production = productionRates[cow->Breed()][clock->HalfSeason()];
    s32 lactation = Lactation(cow);
    cow->milk.Set(scale * ((14000.0f + health) / 20000.0f * (bonus + (lactation + production))));

    SetQuality(cow);
}
