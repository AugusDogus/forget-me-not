#include "game/CharacterProfile.h"
#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/ResidentRecord.h"

#ifdef AWL_HOST
#include "game/RuntimeState.h"
#include "game/SaveGame.h"

static inline s32 SavedActor() {
    return gSaveGame->spouse;
}
#else
extern void* gSaveGame;
extern void* gRuntimeState;

static inline s32 SavedActor() {
    return Field<s32>(gSaveGame, 0x27E54);
}
#endif

CharacterProfile::CharacterProfile(s32 id) : values(NULL) {
    Select(id);
}

void CharacterProfile::Select(s32 id) {
    s32 index = Index(id);
    values = index != NoProfile ? characterProfiles[index] : NULL;
}

u32 CharacterProfile::Get(s32 index) const {
    if (values) {
        switch (index) {
        case Average: {
            const u8* p = values + 35;
            u32 sum = 0;
            for (s32 i = 0; i < 23; ++i) {
                sum += *p++;
            }
            return sum / 23;
        }
        case Unused:
            return 0;
        default:
            return values[index];
        }
    }
    return 0;
}

s32 CharacterProfile::Index(s32 id) {
    s32 row = 0;
    if (id == 1) {
        s32 actor = SavedActor();
        if (actor != 2) {
            s32 variant = 2;
            if (actor != 3) {
                variant = 3;
            }
            row = variant;
        } else {
            row = 1;
        }
    } else {
        for (s32 i = 0; i < 32; ++i) {
            if (id == profileRows[i].id) {
                row = profileRows[i].row;
            }
        }
    }
    return profilesByChapter[row][gClock->Chapter()];
}

// These are individual callbacks in the character query table.
static inline u32 ReadProfile(const ResidentRecord* owner, s32 index) {
    CharacterProfile profile(owner->id);
    return profile.Get(index);
}

#define PROFILE_VALUE(index)                                    \
    u32 ResidentRecord::ProfileValue##index() const {           \
        return ReadProfile(this, index);                        \
    }

PROFILE_VALUE(1)
PROFILE_VALUE(2)
PROFILE_VALUE(3)
PROFILE_VALUE(4)
PROFILE_VALUE(5)
PROFILE_VALUE(6)
PROFILE_VALUE(7)
PROFILE_VALUE(8)
PROFILE_VALUE(9)
PROFILE_VALUE(10)
PROFILE_VALUE(11)
PROFILE_VALUE(12)
PROFILE_VALUE(13)
PROFILE_VALUE(14)
PROFILE_VALUE(15)
PROFILE_VALUE(16)
PROFILE_VALUE(17)
PROFILE_VALUE(18)
PROFILE_VALUE(19)
PROFILE_VALUE(20)
PROFILE_VALUE(21)
PROFILE_VALUE(22)
PROFILE_VALUE(23)
PROFILE_VALUE(24)
PROFILE_VALUE(25)
PROFILE_VALUE(26)
PROFILE_VALUE(27)
PROFILE_VALUE(28)
PROFILE_VALUE(29)
PROFILE_VALUE(30)
PROFILE_VALUE(31)
PROFILE_VALUE(32)
PROFILE_VALUE(33)
PROFILE_VALUE(34)
PROFILE_VALUE(35)
PROFILE_VALUE(36)
PROFILE_VALUE(37)
PROFILE_VALUE(38)
PROFILE_VALUE(39)
PROFILE_VALUE(40)
PROFILE_VALUE(41)
PROFILE_VALUE(42)
PROFILE_VALUE(43)
PROFILE_VALUE(44)
PROFILE_VALUE(45)
PROFILE_VALUE(46)
PROFILE_VALUE(47)
PROFILE_VALUE(48)
PROFILE_VALUE(49)
PROFILE_VALUE(50)
PROFILE_VALUE(51)
PROFILE_VALUE(52)
PROFILE_VALUE(53)
PROFILE_VALUE(54)
PROFILE_VALUE(55)
PROFILE_VALUE(56)
PROFILE_VALUE(57)

u32 ResidentRecord::ActorProfileValue() const {
    s32 actor = SavedActor();
    if (actor != 2) {
        if (actor != 3) {
            if (actor != 4) {
                return 0;
            }
            return ReadProfile(this, 22);
        }
        return ReadProfile(this, 25);
    }
    return ReadProfile(this, 30);
}

u32 ResidentRecord::ConditionalProfileValue() const {
#ifdef AWL_HOST
    if (!gRuntimeState->field3F1) {
        if (!gRuntimeState->field3F3) {
#else
    if (!Field<u8>(gRuntimeState, 0x3F1)) {
        if (!Field<u8>(gRuntimeState, 0x3F3)) {
#endif
            return 0;
        }
        return ReadProfile(this, 33);
    }
    return savedValue;
}

static inline u32 ActorDefault() {
    s32 actor = SavedActor();
    return actor != 2 ? (actor != 3 ? (actor != 4 ? 0 : 50) : 50) : 50;
}

u32 ResidentRecord::ActorDefaultA() const {
    return ActorDefault();
}

u32 ResidentRecord::ActorDefaultB() const {
    return ActorDefault();
}

u32 ResidentRecord::FirstChapterValue12() const {
    if (gClock->Chapter() < 1) {
        return ReadProfile(this, 12);
    }
    return 0;
}

u32 ResidentRecord::ProfileBonus60() const {
    return id == 7 ? 60 : 0;
}

u32 ResidentRecord::ProfileBonus50() const {
    return id == 7 ? 50 : 0;
}

u32 ResidentRecord::FirstChapterValue13() const {
    if (gClock->Chapter() < 1) {
        return ReadProfile(this, 13);
    }
    return 0;
}

static inline u32 ExceptSavedActor(const ResidentRecord* owner, s32 id, s32 index) {
    s32 value = owner->id;
    bool skip = value == id;
    if (skip) {
        s32 saved = SavedActor();
        skip = saved == value;
    }
    if (skip) {
        return 0;
    }
    return ReadProfile(owner, index);
}

u32 ResidentRecord::ProfileExcept2() const {
    return ExceptSavedActor(this, 2, 30);
}

u32 ResidentRecord::ProfileExcept3() const {
    return ExceptSavedActor(this, 3, 25);
}

u32 ResidentRecord::ProfileExcept4() const {
    return ExceptSavedActor(this, 4, 22);
}

#ifndef AWL_HOST
extern "C" ProfileRecord* FindAnimalRecord(void* records, s32 id);
#endif

static inline s32 RecordIndex(s32 id) {
#ifdef AWL_HOST
    const AnimalRecord* record = FindAnimalRecord(&gSaveGame->animals, id);
#else
    ProfileRecord* record = FindAnimalRecord(&Field<u8>(gSaveGame, 0x27E60), id);
#endif
    if (record) {
        if (record->kind != 29) {
            switch (record->kind) {
            case 0: case 1: case 2: case 3: case 4: case 5:
            case 6: case 7: case 8: case 9: case 10: case 11:
            case 12: case 13: case 14: case 15: case 16: case 17:
            case 18: case 19: case 20: case 21: case 22: case 23:
                return 45;
            case 24:
                return 46;
            case 25: case 26:
                return 47;
            case 27:
                return 44;
            }
        } else {
#ifdef AWL_HOST
            switch (record->variant) {
#else
            switch (record->subtype) {
#endif
            case 0: case 1: case 2:
                return 50;
            case 3: case 4:
                return 51;
            }
        }
    }
    return CharacterProfile::Unused;
}

#define RECORD_VALUE(id)                                        \
    u32 ResidentRecord::RecordValue##id() const {               \
        return ReadProfile(this, RecordIndex(id));              \
    }

RECORD_VALUE(49)
RECORD_VALUE(50)
RECORD_VALUE(51)
RECORD_VALUE(52)
RECORD_VALUE(53)
RECORD_VALUE(54)
RECORD_VALUE(55)
RECORD_VALUE(56)
RECORD_VALUE(57)
RECORD_VALUE(58)
RECORD_VALUE(59)
RECORD_VALUE(60)
RECORD_VALUE(61)
RECORD_VALUE(62)
RECORD_VALUE(63)
RECORD_VALUE(64)

u32 ResidentRecord::ProfileAt(s32 index) const {
    return ReadProfile(this, index);
}
