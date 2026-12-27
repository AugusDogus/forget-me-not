#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/IdMapController.h"
#include "game/Location.h"
#include "game/Random.h"
#include "game/RoomActors.h"
#include "game/SavedPositions.h"

struct ResidentAction {
#ifndef AWL_HOST
    ResidentAction(const ResidentAction&);
#endif
    s32 value;
};

struct LocationInfo {
    explicit LocationInfo(s32 location);

    virtual ~LocationInfo() {}

    bool HasFlag(const u32&) const;
    const void* record;
};

struct MapResource {
    MapResource();

    virtual ~MapResource() {}

    const IdResource* resource;
};

struct MapSelection : MapResource {
    MapSelection(s32 room, const Vec* position);

    virtual ~MapSelection() {}

    s32 Location() const;
    s32 map;
};

extern "C" {
void BindRouteMapData(MapResource*, const IdResource*);
void SetRouteMap(MapSelection*, s32);
}

inline MapResource::MapResource() : resource(NULL) {
    BindRouteMapData(this, NULL);
}

inline MapSelection::MapSelection(s32 room, const Vec* position) : map(0) {
    SetRouteMap(this, MapForRoom(room, position));
}

#ifdef AWL_HOST
typedef ChildStats ResidentStats;
#else
struct ResidentStats;
#endif

extern "C" {
extern u32 lbl_80346C48;
extern u32 lbl_80346C4C, lbl_80346C50, lbl_80346C54;
extern u32 lbl_80346C58, lbl_80346C5C, lbl_80346C60;
extern const s8 lbl_8034A420[6];
extern const s8 lbl_8034A438[6];
extern const s8 lbl_8024EFC8[3][6];
ResidentSave* GetResidentSave(Resident*);
#ifdef AWL_HOST
void GetResidentMotionFlags(s32*, Resident*);
u32 GetChildMotionStatType(const u32*);
#else
ResidentAction GetResidentMotionFlags(Resident*);
s32 GetChildMotionStatType(const ResidentAction*);
#endif
f32 GetChildMotionStatAmount(const ResidentAction*);
s32 SpouseIndex(s32);
u32 ResidentProfileValue(const ResidentSave*, s32);
u32 GetChildSkillAbility(const ResidentStats*, s32);
u32 GetChildAbilityPoints(const ResidentStats*, s32);
u32 GetChildInterestPoints(const ResidentStats*, s32);
void SetChildAbilityPoints(ResidentStats*, s32, u32);
void SetChildInterestPoints(ResidentStats*, s32, u32);
bool IsChildInterestType4Pending(const RoomActors*);
bool IsChildInterestType1Pending(const RoomActors*);
bool IsChildInterestType6Pending(const RoomActors*);
bool IsChildInterestType5Pending(const RoomActors*);
bool IsChildInterestType2Pending(const RoomActors*);
bool IsChildInterestType3Pending(const RoomActors*);
void ClearChildInterestFlags(RoomActors*);

static inline s32 StatIndex(s32 type) {
    return lbl_8034A420[type - 1];
}

static inline ResidentStats* Stats() {
#ifdef AWL_HOST
    return &gSaveGame->childStats;
#else
    return &Field<ResidentStats>(gSaveGame, 0x14A68);
#endif
}

static inline u32 Primary(s32 type) {
    if (type) {
        s32 index = StatIndex(type);
        return GetChildSkillAbility(Stats(), index);
    }
    return 0;
}

static inline void IncreaseSecondary(s32 type, f32 mood, f32 multiplier) {
    u32 primary = Primary(type);
    f32 first = 0.5f + primary / 1.5f;
    f32 second = 0.25f + (1.5f * mood) / 1.75f;
    if (type) {
        ResidentStats* stats = Stats();
        s32 index = StatIndex(type);
        SetChildInterestPoints(stats, index,
                    GetChildInterestPoints(stats, index) +
                        static_cast<u32>(multiplier * (100.0f * first * second)));
    }
}

static inline void AddPrimaryPoints(s32 type, f32 amount, f32 factor, f32 percent) {
    if (type) {
        ResidentStats* stats = Stats();
        s32 index = StatIndex(type);
        SetChildAbilityPoints(stats, index,
                    GetChildAbilityPoints(stats, index) + static_cast<u32>(factor * (amount * percent)));
    }
}

static inline void IncreasePrimary(s32 type, f32 amount) {
    if (type) {
#ifdef AWL_HOST
        s32 spouse = SpouseIndex(gSaveGame->spouse);
#else
        s32 spouse = SpouseIndex(Field<s32>(gSaveGame, 0x27E54));
#endif
        s32 column = StatIndex(type);
        u32 chapter = gClock->Chapter();
        f32 percent = lbl_8034A438[chapter];
        f32 factor = lbl_8024EFC8[spouse == -1 ? 0 : spouse][column] / 10.0f;
        AddPrimaryPoints(type, amount, factor, percent);
    }
}

void UpdateChildStatsFromActivity(Resident* self) {
    ResidentSave* save = GetResidentSave(self);
#ifdef AWL_HOST
    ResidentAction action;
    GetResidentMotionFlags(&action.value, self);
    u32 flags = action.value;
    s32 type = GetChildMotionStatType(&flags);
    f32 mood = save->mood;
    if (save->mood > NextRandom() % (lbl_80346C48 + 1)) {
#else
    ResidentAction action(GetResidentMotionFlags(self));
    s32 type = GetChildMotionStatType(&action);
    f32 mood = Field<u8>(save, 7);
    if (Field<u8>(save, 7) > NextRandom() % (lbl_80346C48 + 1)) {
#endif
        if (type) {
            IncreaseSecondary(type, mood, 1.0f);
        } else {
#ifdef AWL_HOST
            LocationInfo info(MapSelection(self->room, &self->position).Location());
#else
            LocationInfo info(MapSelection(self->room, &Field<Vec>(self, 0x4C)).Location());
#endif
            if (info.HasFlag(lbl_80346C4C)) {
                IncreaseSecondary(1, mood, 1.0f);
            }
            if (info.HasFlag(lbl_80346C50)) {
                IncreaseSecondary(2, mood, 1.0f);
            }
            if (info.HasFlag(lbl_80346C54)) {
                IncreaseSecondary(5, mood, 1.0f);
            }
            if (info.HasFlag(lbl_80346C58)) {
                IncreaseSecondary(3, mood, 1.0f);
            }
            if (info.HasFlag(lbl_80346C5C)) {
                IncreaseSecondary(4, mood, 1.0f);
            }
            if (info.HasFlag(lbl_80346C60)) {
                IncreaseSecondary(6, mood, 1.0f);
            }
        }
    }
    if (type) {
        IncreasePrimary(type, GetChildMotionStatAmount(&action));
    }
    SavedPositions* positions = gSaveGame;
    if (positions->rooms[0] == positions->rooms[1]) {
        Vec first = positions->positions[0];
        Vec second = positions->positions[1];
        second.y = 0.0f;
        first.y = 0.0f;
        if (PSVECSquareDistance(&first, &second) < 100.0f) {
            RoomActors* actors = Singleton<RoomActors, &roomActors>::Instance();
            f32 multiplier = 0.1f + 1.9f * ResidentProfileValue(save, 0) / 100.0f;
            if (IsChildInterestType4Pending(actors)) {
                IncreaseSecondary(4, mood, multiplier);
            }
            if (IsChildInterestType1Pending(actors)) {
                IncreaseSecondary(1, mood, multiplier);
            }
            if (IsChildInterestType6Pending(actors)) {
                IncreaseSecondary(6, mood, multiplier);
            }
            if (IsChildInterestType5Pending(actors)) {
                IncreaseSecondary(5, mood, multiplier);
            }
            if (IsChildInterestType2Pending(actors)) {
                IncreaseSecondary(2, mood, multiplier);
            }
            if (IsChildInterestType3Pending(actors)) {
                IncreaseSecondary(3, mood, multiplier);
            }
            ClearChildInterestFlags(actors);
        }
    }
}
}
