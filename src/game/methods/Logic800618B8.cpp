#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/RoomActors.h"

struct ResidentSleep {
    s32 type;
    virtual ~ResidentSleep();
    Resident* resident;
};

#ifdef AWL_HOST
#include "game/SaveGame.h"
typedef SaveGame FamilyData;
typedef Affection PercentGauge;
#else
struct PercentGauge {
    u8 prefix[0x1C];
    u8 base;
    u8 value;
    u8 previous;
    u8 padding;
};

struct FamilyData {
    u8 field00[0x14AF0];
    PercentGauge gauges[3];
};

struct Livestock;
#endif

extern "C" {
#ifndef AWL_HOST
extern FamilyData* gSaveGame;
#endif
s32 SpouseIndex(s32);
void RecalculatePartnerAffection(PercentGauge*, s16);
s32 CalculateSepiliaAffectionChange(ResidentSleep*);
s32 CalculateMuumuuAffectionChange(ResidentSleep*);
s32 CalculateNamiAffectionChange(ResidentSleep*);
s32 GetSepiliaFriendshipModifier(ResidentSleep*);
u32 GetSharedPartnerAffectionBonus(ResidentSleep*);
s32 GetSepiliaAnimalAffectionBonus(ResidentSleep*);
s32 GetSepiliaTalkPenalty(ResidentSleep*);
s32 GetMuumuuTalkBonus(ResidentSleep*);
s32 GetMuumuuTalkPenaltyForGuratGroup(ResidentSleep*);
s32 GetMuumuuTalkPenaltyForSepiliaGroup(ResidentSleep*);
#ifdef AWL_HOST
u8 GetResidentConversationCount(const ResidentSave*);
#else
u32 GetResidentConversationCount(const ResidentSave*);
#endif
u32 ResidentProfileValue(const ResidentSave*, s32);
#ifdef AWL_HOST
f32 GetMaxBirdAffectionPercent(AnimalData*, f32);
f32 GetMaxLivestockAffectionPercent(AnimalData*, f32);
#else
u32 CountBirds(const Livestock*);
u32 CountLivestock(const Livestock*);
f32 GetMaxBirdAffectionPercent(Livestock*, f32);
f32 GetMaxLivestockAffectionPercent(Livestock*, f32);
#endif

void ApplyDailyPartnerAffection(ResidentSleep* self) {
    if (static_cast<s32>(gClock->Chapter()) == 0) {
        s32 slot = SpouseIndex(self->resident->id);
        if (slot != -1) {
            s32 delta =
                slot != 0 ? (slot != 1 ? CalculateNamiAffectionChange(self) : CalculateMuumuuAffectionChange(self)) : CalculateSepiliaAffectionChange(self);
#ifdef AWL_HOST
            RecalculatePartnerAffection(&gSaveGame->partnerAffection[slot], delta);
#else
            RecalculatePartnerAffection(&gSaveGame->gauges[slot], delta);
#endif
        }
    }
}

s32 CalculateSepiliaAffectionChange(ResidentSleep* self) {
    s32 base = GetSepiliaFriendshipModifier(self);
    u32 common = GetSharedPartnerAffectionBonus(self);
    s32 bonus = GetSepiliaAnimalAffectionBonus(self);
    s32 penalty = GetSepiliaTalkPenalty(self);
    return base + common + bonus + penalty;
}

s32 CalculateMuumuuAffectionChange(ResidentSleep* self) {
    s32 base = GetMuumuuTalkBonus(self);
    u32 common = GetSharedPartnerAffectionBonus(self);
    s32 bonus = GetMuumuuTalkPenaltyForGuratGroup(self);
    s32 penalty = GetMuumuuTalkPenaltyForSepiliaGroup(self);
    return base + common + bonus + penalty;
}

s32 CalculateNamiAffectionChange(ResidentSleep*) {
    FamilyData* data = Singleton<FamilyData, &gSaveGame>::Instance();
    ResidentSave* first = SavedResident(data, 20);
    ResidentSave* second = SavedResident(data, 21);
    ResidentSave* third = SavedResident(data, 23);
    u32 a = GetResidentConversationCount(first);
    u32 b = GetResidentConversationCount(second);
    u32 c = GetResidentConversationCount(third);
    u32 firstScore = ResidentProfileValue(first, 0);
    u32 secondScore = ResidentProfileValue(second, 0);
    u32 thirdScore = ResidentProfileValue(third, 0);
    u32 amount = a + b + c;
    u32 score = firstScore + secondScore + thirdScore;
    f32 factor;
    if (score < 150) {
        factor = 0.0f;
    } else if (score < 210) {
        factor = 1.5f * score / 60.0f;
    } else {
        factor = 0.0f;
    }
    return static_cast<s32>(amount * factor / 24.0f);
}

s32 GetSepiliaAnimalAffectionBonus(ResidentSleep*) {
#ifdef AWL_HOST
    AnimalData* animals = &gSaveGame->animals;
#else
    Livestock* animals = &Field<Livestock>(gSaveGame, 0x27E60);
#endif
    if (CountBirds(animals) + CountLivestock(animals)) {
        return static_cast<s32>(10.0f * GetMaxBirdAffectionPercent(animals, GetMaxLivestockAffectionPercent(animals, 0.0f)) / 100.0f);
    }
    return 0;
}

static inline s32 GroupPenalty(s32 first, s32 second, s32 third, s32 fourth) {
    FamilyData* data = gSaveGame;
    u32 a = GetResidentConversationCount(SavedResident(data, first));
    u32 b = GetResidentConversationCount(SavedResident(data, second));
    u32 c = GetResidentConversationCount(SavedResident(data, third));
    u32 d = GetResidentConversationCount(SavedResident(data, fourth));
    GameTime now = *gClock;
    u32 divisor = (now.Season() + 1) * (now.Day() + 1) * 16;
    return (a + b + c + d) / divisor < 1 ? 0 : -10;
}

s32 GetSepiliaTalkPenalty(ResidentSleep*) {
    return GroupPenalty(4, 3, 28, 12);
}

s32 GetMuumuuTalkBonus(ResidentSleep*) {
    u32 amount = GetResidentConversationCount(SavedResident(gSaveGame, 3));
    GameTime now = *gClock;
    u32 divisor = (now.Day() + 1) * (now.Season() + 1) * 5;
    return amount / divisor < 1 ? 0 : 10;
}

s32 GetMuumuuTalkPenaltyForGuratGroup(ResidentSleep*) {
    return GroupPenalty(14, 11, 15, 12);
}

s32 GetMuumuuTalkPenaltyForSepiliaGroup(ResidentSleep*) {
    return GroupPenalty(2, 4, 28, 12);
}
}
