#include "game/Field.h"
#include "game/RoomActors.h"
#include "game/Virtual.h"

#ifdef AWL_HOST
#include "game/ResidentBehavior.h"
#include "game/SaveGame.h"

extern "C" {
bool IsResidentMoodLow(Resident*);
bool IsResidentActivityScoreHigh(const Resident*);
bool IsResidentActivityScoreLow(const Resident*);

bool CheckResidentMotionCondition(ResidentMode* self, u32 condition) {
    Resident* resident = self->resident;
    const ChildStats* stats = &gSaveGame->childStats;
    const CollectionBox& box = gSaveGame->collectionBox;
    switch (condition) {
    case 0: return true;
    case 1: return resident->id == gSaveGame->spouse;
    case 2: return IsResidentMoodLow(resident);
    case 3: return !IsResidentMoodLow(resident) && IsResidentActivityScoreHigh(resident);
    case 4: return IsResidentActivityScoreLow(resident);
    case 5: return IsChildSkillAbilityHigh(stats, ChildStats::Athletics);
    case 6: return IsChildSkillInterestHigh(stats, ChildStats::Ranching);
    case 7: return IsChildSkillInterestHigh(stats, ChildStats::Farming);
    case 8: return !IsResidentMoodLow(resident) && IsChildSkillInterestHigh(stats, ChildStats::Music);
    case 9: return IsChildSkillInterestHigh(stats, ChildStats::Art);
    case 10: return !IsResidentMoodLow(resident) && IsChildSkillInterestHigh(stats, ChildStats::Athletics);
    case 11: return IsChildSkillInterestHigh(stats, ChildStats::Scholarship);
    case 12: return box.HasItem(0x45A) || box.HasItem(0x45B) || box.HasItem(0x45C) || box.HasItem(0x45D);
    case 13: return box.HasItem(0x466) || box.HasItem(0x467);
    case 14: return box.HasItem(0x459);
    case 15: return box.HasItem(0x468);
    case 16: return gSaveGame->refrigerator.Empty();
    case 17: return !gSaveGame->refrigerator.Empty();
    default: return false;
    }
}
}
#else
extern "C" {
ResidentSave* GetResidentSave(Resident*);
bool IsResidentMoodLow(Resident*);
bool IsResidentActivityScoreHigh(Resident*);
bool IsResidentActivityScoreLow(Resident*);
bool IsChildSkillAbilityHigh(void*, s32);
bool IsChildSkillInterestHigh(void*, s32);
extern u8* gSaveGame;

typedef Method2<4, 0x10, bool, u8*, s32> CheckActor;
typedef Method1<4, 0x1C, bool, s32> CheckEvent;

static inline CheckEvent* Events() {
    return &Field<CheckEvent>(gSaveGame, 0x118C8);
}

static inline u8* Stats() {
    return gSaveGame + 0x14A68;
}

bool CheckResidentMotionCondition(void* self, u32 condition) {
    s32 id = Field<Resident*>(self, 8)->id;
    bool spouse = id == Field<s32>(gSaveGame, 0x27E54);
    bool active = Field<CheckActor>(gSaveGame, 0x1480).Invoke(gSaveGame + 0x20000, id);
    GetResidentSave(Field<Resident*>(self, 8));
    u8* stats = Stats();
    CheckEvent& events = *Events();
    switch (condition) {
    case 0:
        return true;
    case 1:
        return spouse;
    case 2:
        return IsResidentMoodLow(Field<Resident*>(self, 8));
    case 3:
        return !IsResidentMoodLow(Field<Resident*>(self, 8)) && IsResidentActivityScoreHigh(Field<Resident*>(self, 8));
    case 4:
        return IsResidentActivityScoreLow(Field<Resident*>(self, 8));
    case 5:
        return IsChildSkillAbilityHigh(stats, 2);
    case 6:
        return IsChildSkillInterestHigh(stats, 0);
    case 7:
        return IsChildSkillInterestHigh(stats, 1);
    case 8:
        return !IsResidentMoodLow(Field<Resident*>(self, 8)) && IsChildSkillInterestHigh(stats, 3);
    case 9:
        return IsChildSkillInterestHigh(stats, 4);
    case 10:
        return !IsResidentMoodLow(Field<Resident*>(self, 8)) && IsChildSkillInterestHigh(stats, 2);
    case 11:
        return IsChildSkillInterestHigh(stats, 5);
    case 12:
        return events.Invoke(0x45A) || events.Invoke(0x45B) || events.Invoke(0x45C) ||
               events.Invoke(0x45D);
    case 13:
        return events.Invoke(0x466) || events.Invoke(0x467);
    case 14:
        return events.Invoke(0x459);
    case 15:
        return events.Invoke(0x468);
    case 16:
        return active;
    case 17:
        return !active;
    default:
        return false;
    }
}
}
#endif
