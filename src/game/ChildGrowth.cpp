#include "game/FrameEvents.h"
#include "game/ResidentTraits.h"
#include "game/RoomActors.h"
#include "game/ChildStats.h"
#ifdef AWL_HOST
#include "game/SaveGame.h"
#endif

extern "C" {
// Each chapter tier has an ability and interest limit per skill.
SkillLimit childSkillLimits[3][6] = {
    {{80, 120}, {80, 120}, {80, 120}, {80, 120}, {80, 120}, {80, 120}},
    {{300, 240}, {300, 240}, {300, 240}, {300, 240}, {300, 240}, {300, 240}},
    {{600, 320}, {600, 320}, {600, 320}, {600, 320}, {600, 320}, {600, 320}},
};

void SetChildSkillAbility(ChildStats* self, s32 index, u32 value) {
    if (value > 1000)
        value = 1000;
    self->entries[index].ability = value;
}

void SetChildSkillInterest(ChildStats* self, s32 index, u32 value) {
    if (value > 1000)
        value = 1000;
    self->entries[index].interest = value;
}

bool IsChildSkillAbilityHigh(const ChildStats* self, s32 index) {
    return self->entries[index].ability * 100u / childSkillLimits[GetChildSkillLimitTier()][index].ability >= 70;
}

bool IsChildSkillInterestHigh(const ChildStats* self, s32 index) {
    return self->entries[index].interest * 100u / childSkillLimits[GetChildSkillLimitTier()][index].interest >= 70;
}

s32 GetChildSkillLimitTier() {
    u32 chapter = gClock->Chapter();
    if (chapter >= 2) {
        s32 tier = 1;
        if (chapter >= 3)
            tier = 2;
        return tier;
    }
    return 0;
}
}

#ifndef AWL_HOST
struct ChildSave {
    u8 data[0x27E54];
    s32 spouse;
};
#endif

static inline u8 ClampTrait(s32 value) {
    if (value < 0)
        value = 0;
    else if (value > 100)
        value = 100;
    return value;
}

extern "C" {
#ifndef AWL_HOST
extern ChildSave* gSaveGame;
#endif
extern const s8 trait66Base[4] = {50, 50, 10, 30};
extern const s8 trait64Base[4] = {50, 50, 10, 70};
extern const s8 trait65Base[4] = {50, 50, 80, 20};
s32 SpouseIndex(s32 actor);

void UpdateDailyChildSkills(ChildStats* self) {
    self->dailyChildInteractionCount = 0;
    for (s32 i = 0; i < 6; ++i) {
        ChildSkill& skill = self->entries[i];
        if (skill.abilityPoints > 40000) {
            if (skill.ability < 1000)
                ++skill.ability;
            skill.abilityPoints -= 40000;
        }
        if (skill.interestPoints > 40000) {
            if (skill.interest < 1000)
                ++skill.interest;
            skill.interestPoints -= 40000;
        }
    }

    s32 family = SpouseIndex(gSaveGame->spouse) + 1;
    f32 base = trait66Base[family];
    u32 athletics = GetChildSkillAbility(self, ChildStats::Athletics);
    u32 music = GetChildSkillAbility(self, ChildStats::Music);
    u32 art = GetChildSkillAbility(self, ChildStats::Art);
    u32 ranching = GetChildSkillAbility(self, ChildStats::Ranching);
    u32 farming = GetChildSkillAbility(self, ChildStats::Farming);
    self->third = ClampTrait(farming * 10 / 1000 +
                             (ranching * 10 / 1000 + (base + athletics * 50 / 1000 -
                                                     music * 30 / 1000 - art * 30 / 1000)));
    base = trait64Base[family];
    u32 scholarship = GetChildSkillAbility(self, ChildStats::Scholarship);
    athletics = GetChildSkillAbility(self, ChildStats::Athletics);
    self->first = ClampTrait(base + scholarship * 50 / 1000 - athletics * 50 / 1000);
    base = trait65Base[family];
    self->second = ClampTrait(base - self->first * 50 / 100);
}
}

inline ResidentTraits::~ResidentTraits() {}

#ifdef __MWERKS__
// The preceding table shares the original read-only block with the growth arrays.
static const s32 residentData[23] = {3, 2, 7, 3, 1, 2, 2, 3, 3, 2, 2, 2,
                                     3, 3, 2, 3, 3, 7, 7, 1, 0, 0, 0};
#endif
static const s8 initialInterest[4][6] = {
    {80, 100, 50, 50, 0, 0},
    {80, 100, 50, 50, 0, 0},
    {100, 0, 100, 80, 0, 0},
    {0, 80, 0, 0, 100, 0},
};
static const s16 growthRates[6] = {0, 12000, 16000, 9000, 8000, 0};
static const s8 growthWeights[4][6] = {
    {10, 10, 10, 10, 10, 10},
    {18, 18, 10, 13, 12, 10},
    {12, 7, 15, 18, 10, 7},
    {10, 15, 7, 15, 15, 15},
};

extern "C" u32 ResidentProfileValue(const ResidentSave*, s32);

extern "C" void UpdateChildSkillsForChapter(ChildStats* self, u32 chapter) {
    self->dailyChildInteractionCount = 0;
    s32 family = SpouseIndex(gSaveGame->spouse) + 1;
    if (chapter <= 1) {
        const s8* initial = initialInterest[family];
        for (u32 i = 0; i < 6; ++i) {
            ChildSkill& skill = self->entries[i];
            skill.ability = 0;
            skill.interest = initial[i];
            skill.abilityPoints = 0;
            skill.interestPoints = 0;
            skill.previousAbility = 0;
        }
        ResidentTraits traits(1);
        self->first = traits.First();
        self->second = traits.Second();
        self->third = traits.Third();
    } else {
        f32 rate = growthRates[chapter] / 100.0f;
        const s8* weights = growthWeights[family];
        for (u32 i = 0; i < 6; ++i) {
            ChildSkill& skill = self->entries[i];
            f32 progress = 0.5f + (skill.ability - skill.previousAbility) / 1000.0f;
            f32 interest;
            if (static_cast<f32>(skill.interest) >= static_cast<f32>(GetChildSkillInterestLimit(self, i)))
                interest = 1.5f;
            else
                interest = 0.5f + skill.interest / 850.0f;
            u16 next = skill.ability +
                       static_cast<s32>((weights[i] / 10.0f) * (interest * (rate * progress)));
            if (next > 1000)
                next = 1000;
            skill.previousAbility = skill.ability;
            skill.ability = next;
        }

        ResidentSave* child = SavedResident(gSaveGame, 1);
        ResidentTraits traits(1);
        u32 score = ResidentTraits(1).Score();
        if (self->third >= 70)
            self->flags[0].Set();
        if (GetChildSkillInterest(self, ChildStats::Scholarship) >=
            0.5 * GetChildSkillInterestLimit(self, ChildStats::Scholarship))
            self->flags[1].Set();
        self->flags[2].Set(GetChildSkillInterest(self, ChildStats::Art) >=
                               0.7 * GetChildSkillInterestLimit(self, ChildStats::Art) &&
                           ResidentProfileValue(child, 20) < 60);
        if (ResidentProfileValue(child, 20) >= 60)
            self->flags[3].Set();
        if (ResidentProfileValue(child, 23) >= 60)
            self->flags[4].Set();
        self->flags[5].Set(
            GetChildSkillInterest(self, ChildStats::Music) >= 0.7 * GetChildSkillInterestLimit(self, ChildStats::Music));
        self->flags[6].Set(
            GetChildSkillInterest(self, ChildStats::Farming) >= 0.7 * GetChildSkillInterestLimit(self, ChildStats::Farming));
        self->flags[7].Set(chapter == 2 && score >= 50);
        self->flags[8].Set(
            GetChildSkillInterest(self, ChildStats::Athletics) >= 0.7 * GetChildSkillInterestLimit(self, ChildStats::Athletics));
        if (ResidentProfileValue(child, 11) >= 50 && ResidentProfileValue(child, 13) >= 50)
            self->flags[9].Set();
        if (ResidentProfileValue(child, 21) >= 50)
            self->flags[10].Set();
        self->flags[11].Set(score >= 70 && GetChildSkillInterest(self, ChildStats::Scholarship) >=
                                               0.5 * GetChildSkillInterestLimit(self, ChildStats::Scholarship));
        self->flags[12].Set(
            GetChildSkillInterest(self, ChildStats::Scholarship) >= 0.8 * GetChildSkillInterestLimit(self, ChildStats::Scholarship));
        if (ResidentProfileValue(child, 24) >= 60 && ResidentProfileValue(child, 25) >= 60)
            self->flags[13].Set();
        self->flags[14].Set(score >= 80 && self->third < 40);
        self->flags[15].Set(score < 50);
    }
}
