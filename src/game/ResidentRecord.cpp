#include "game/CharacterProfile.h"
#include "game/Field.h"
#include "game/ChildStats.h"
#include "game/ResidentRecord.h"
#ifdef AWL_HOST
#include "game/SaveGame.h"
#endif

extern "C" {
#ifndef AWL_HOST
extern void* gSaveGame;
#endif
void UnsetGameTime(GameTime*);
void ClearResidentLocationHistory(ResidentRecord*);
}

inline void ResidentRecord::ResetTimes() {
    UnsetGameTime(&itemExpiry);
    UnsetGameTime(&sleepTransition);
    UnsetGameTime(&departure);
    UnsetGameTime(&scheduleStart);
}

ResidentRecord::ResidentRecord()
    : id(-1), taskType(0), mood(50), energy(1), introduced(0), greeted(0), statTopic(0), savedValue(0),
      talkCount(0), dailyTalkCount(0), field12(0), field13(0), previousItem(0), receivedItem(0), elapsed(0),
      duration(0), minimum(0), dailySchedule(0), scheduleStep(0), actionSequence(0), actionStep(0), location(0),
      previousLocation(0) {
    ClearResidentLocationHistory(this);
    ResetTimes();
    flags.Clear();
    options.Clear();
}

ResidentRecord::~ResidentRecord() {}

void ResidentRecord::Reset(u32 mode) {
    ResetTimes();
    options.Clear();
    bool active = mode >= 1;
    switch (id) {
    case 1:
    case 14:
    case 15:
    case 16:
        SetSavedResidentTaskType(this, active != 0 ? 1 : 0);
        break;
    case 18:
        SetSavedResidentTaskType(this, active ? 0 : 1);
        break;
    case 4: {
#ifdef AWL_HOST
        s32 spouse = gSaveGame->spouse;
#else
        s32 spouse = Field<s32>(gSaveGame, 0x27E54);
#endif
        if (spouse != id) {
            SetSavedResidentTaskType(this, mode != 1 ? 1 : 0);
        } else {
            SetSavedResidentTaskType(this, 1);
        }
        break;
    }
    default:
        SetSavedResidentTaskType(this, 1);
        break;
    }
}

bool ResidentRecord::HasLocation(s32 value) const {
    if (value == location) {
        return true;
    }
    if (value == previousLocation) {
        return true;
    }
    for (s32 i = 0; i < 3; ++i) {
        if (visited[i] == value) {
            return true;
        }
    }
    return false;
}

extern "C" bool HasResidentSeenTopicLine(ResidentRecord* record, s32 group, s32 bit) {
    return record->flags[group * 3 + bit].value != 0;
}

extern "C" bool HasChildSeenTopicLine(ResidentRecord* record, s32 group, s32 bit) {
    return record->flags[group * 3 + bit].value != 0;
}

extern "C" bool HasResidentSeenGreeting(ResidentRecord* record, s32 bit) {
    return record->options[bit].value != 0;
}

namespace ResidentQueries {
typedef u32 (ResidentRecord::*Reader)() const;

struct Entry {
    u32 id;
    Reader read;
};

struct Filter {
    explicit Filter(s32);

    virtual ~Filter() {}

    const u8* data;
};
} // namespace ResidentQueries

using namespace ResidentQueries;
extern "C" {
bool TestResidentLocationFlag(const Filter*, const u32*);

u32 GetResidentLocationScore(const ResidentRecord* resident, s32 id) {
    static Entry entries[] = {
        {2, &ResidentRecord::GetSavedProfileValue},
        {3, &ResidentRecord::ProfileValue1},
        {4, &ResidentRecord::ProfileValue30},
        {5, &ResidentRecord::ProfileValue25},
        {6, &ResidentRecord::ProfileValue22},
        {7, &ResidentRecord::ProfileValue19},
        {8, &ResidentRecord::ProfileValue26},
        {9, &ResidentRecord::ProfileValue2},
        {10, &ResidentRecord::ProfileValue3},
        {11, &ResidentRecord::ProfileValue4},
        {12, &ResidentRecord::ProfileValue5},
        {13, &ResidentRecord::ProfileValue6},
        {14, &ResidentRecord::ProfileValue7},
        {15, &ResidentRecord::ProfileValue8},
        {16, &ResidentRecord::ProfileValue9},
        {17, &ResidentRecord::ProfileValue10},
        {18, &ResidentRecord::ProfileValue11},
        {19, &ResidentRecord::ProfileValue12},
        {20, &ResidentRecord::ProfileValue13},
        {21, &ResidentRecord::ProfileValue14},
        {22, &ResidentRecord::ProfileValue15},
        {23, &ResidentRecord::ProfileValue16},
        {24, &ResidentRecord::ProfileValue17},
        {25, &ResidentRecord::ProfileValue18},
        {26, &ResidentRecord::ProfileValue20},
        {27, &ResidentRecord::ProfileValue21},
        {28, &ResidentRecord::ProfileValue23},
        {29, &ResidentRecord::ProfileValue24},
        {30, &ResidentRecord::ProfileValue27},
        {31, &ResidentRecord::ProfileValue28},
        {32, &ResidentRecord::ProfileValue29},
        {33, &ResidentRecord::ProfileValue31},
        {34, &ResidentRecord::ProfileValue32},
        {35, &ResidentRecord::ProfileValue33},
        {36, &ResidentRecord::ProfileValue34},
        {37, &ResidentRecord::ProfileValue35},
        {38, &ResidentRecord::ProfileValue36},
        {39, &ResidentRecord::ProfileValue37},
        {40, &ResidentRecord::ProfileValue38},
        {41, &ResidentRecord::ProfileValue39},
        {42, &ResidentRecord::ProfileValue40},
        {43, &ResidentRecord::ProfileValue41},
        {44, &ResidentRecord::ProfileValue42},
        {45, &ResidentRecord::ProfileValue43},
        {46, &ResidentRecord::ProfileValue44},
        {47, &ResidentRecord::ProfileValue45},
        {48, &ResidentRecord::ProfileValue46},
        {49, &ResidentRecord::ProfileValue47},
        {50, &ResidentRecord::ProfileValue48},
        {51, &ResidentRecord::ProfileValue49},
        {52, &ResidentRecord::ProfileValue50},
        {53, &ResidentRecord::ProfileValue51},
        {54, &ResidentRecord::ProfileValue52},
        {55, &ResidentRecord::ProfileValue53},
        {56, &ResidentRecord::ProfileValue54},
        {57, &ResidentRecord::ProfileValue55},
        {58, &ResidentRecord::ProfileValue56},
        {59, &ResidentRecord::ProfileValue57},
        {60, &ResidentRecord::ActorProfileValue},
        {61, &ResidentRecord::GetSecondResidentTraitScore},
        {62, &ResidentRecord::ConditionalProfileValue},
        {63, &ResidentRecord::ActorDefaultA},
        {64, &ResidentRecord::ActorDefaultB},
        {65, &ResidentRecord::ProfileBonus60},
        {66, &ResidentRecord::ProfileBonus50},
        {67, &ResidentRecord::FirstChapterValue12},
        {68, &ResidentRecord::FirstChapterValue13},
        {69, &ResidentRecord::ProfileExcept2},
        {70, &ResidentRecord::ProfileExcept3},
        {71, &ResidentRecord::ProfileExcept4},
    };
    Filter filter(id);
    u32 total = 0, count = 0;
    for (u32 i = 0; i < 70; ++i) {
        const Entry& entry = entries[i];
        if (TestResidentLocationFlag(&filter, &entry.id)) {
            total += (resident->*entry.read)();
            ++count;
        }
    }
    return count ? total / count : 0;
}

u32 ResidentProfileValue(const ResidentRecord* resident, s32 id) {
    static Entry entries[] = {
        {0, &ResidentRecord::GetSavedProfileValue},     {1, &ResidentRecord::ProfileValue1},
        {2, &ResidentRecord::ProfileValue30},  {3, &ResidentRecord::ProfileValue25},
        {4, &ResidentRecord::ProfileValue22},  {5, &ResidentRecord::ProfileValue19},
        {6, &ResidentRecord::ProfileValue26},  {7, &ResidentRecord::ProfileValue2},
        {8, &ResidentRecord::ProfileValue3},   {9, &ResidentRecord::ProfileValue4},
        {10, &ResidentRecord::ProfileValue5},  {11, &ResidentRecord::ProfileValue6},
        {12, &ResidentRecord::ProfileValue7},  {13, &ResidentRecord::ProfileValue8},
        {14, &ResidentRecord::ProfileValue9},  {15, &ResidentRecord::ProfileValue10},
        {16, &ResidentRecord::ProfileValue11}, {17, &ResidentRecord::ProfileValue12},
        {18, &ResidentRecord::ProfileValue13}, {19, &ResidentRecord::ProfileValue14},
        {20, &ResidentRecord::ProfileValue15}, {21, &ResidentRecord::ProfileValue16},
        {22, &ResidentRecord::ProfileValue17}, {23, &ResidentRecord::ProfileValue18},
        {24, &ResidentRecord::ProfileValue20}, {25, &ResidentRecord::ProfileValue21},
        {26, &ResidentRecord::ProfileValue23}, {27, &ResidentRecord::ProfileValue24},
        {28, &ResidentRecord::ProfileValue27}, {29, &ResidentRecord::ProfileValue28},
        {30, &ResidentRecord::ProfileValue29}, {31, &ResidentRecord::ProfileValue31},
        {32, &ResidentRecord::ProfileValue34}, {33, &ResidentRecord::ProfileValue34},
        {34, &ResidentRecord::ProfileValue34}, {35, &ResidentRecord::ProfileValue32},
        {36, &ResidentRecord::ProfileValue33}, {38, &ResidentRecord::ProfileValue56},
        {39, &ResidentRecord::ProfileValue48}, {40, &ResidentRecord::ProfileValue48},
        {41, &ResidentRecord::ProfileValue49}, {42, &ResidentRecord::ProfileValue49},
        {43, &ResidentRecord::ProfileValue49}, {44, &ResidentRecord::ProfileValue52},
        {45, &ResidentRecord::ProfileValue54}, {46, &ResidentRecord::ProfileValue55},
        {47, &ResidentRecord::ProfileValue53}, {49, &ResidentRecord::RecordValue49},
        {50, &ResidentRecord::RecordValue50},  {51, &ResidentRecord::RecordValue51},
        {52, &ResidentRecord::RecordValue52},  {53, &ResidentRecord::RecordValue53},
        {54, &ResidentRecord::RecordValue54},  {55, &ResidentRecord::RecordValue55},
        {56, &ResidentRecord::RecordValue56},  {57, &ResidentRecord::RecordValue57},
        {58, &ResidentRecord::RecordValue58},  {59, &ResidentRecord::RecordValue59},
        {60, &ResidentRecord::RecordValue60},  {61, &ResidentRecord::RecordValue61},
        {62, &ResidentRecord::RecordValue62},  {63, &ResidentRecord::RecordValue63},
        {64, &ResidentRecord::RecordValue64},
    };
    for (u32 i = 0; i < 63; ++i) {
        const Entry& entry = entries[i];
        if ((s32)entry.id == id)
            return (resident->*entry.read)();
    }
    return 0;
}
}

void ResidentRecord::AssignProfile(s32 actor) {
    id = actor;
    CharacterProfile profile(actor);
    savedValue = profile.Get(0);
}

struct ResidentTraits {
    explicit ResidentTraits(s32 id);
    virtual ~ResidentTraits() {}

    s32 Second() const;
    s32 id;
    const u8* data;
};

u32 ResidentRecord::GetSecondResidentTraitScore() const {
    ResidentTraits traits(id);
    return traits.Second();
}

ChildStats::ChildStats() : first(50), second(50), third(50), dailyChildInteractionCount(0), field68(0) {
    flags.Clear();
}
