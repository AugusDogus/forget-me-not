#include "game/Field.h"
#include "game/ResidentDirections.inl"
#include "game/FrameEvents.h"
#include "game/Random.h"
#include "game/RoomActors.h"

#ifdef AWL_HOST
#include "game/ResidentBehavior.h"
#include "game/ResidentMotion.h"
#include "game/ResidentLocations.h"
#include "game/SaveGame.h"
struct ActionState;
#else
enum LocationId { NoLocation = -1, LastLocation = 193 };

struct Class_802A9B30 {
    Class_802A9B30(const Class_802A9B30&);

    virtual ~Class_802A9B30() {}

    const void* record;
    u32 index;

    bool InChapter(u32 chapter) const;
    bool HasFlag(u32 bit) const;
    bool HasLocation(s32 location) const;
    s32 Variant() const;
    u32 Condition() const;
};

struct Class_802A9B18 {
    explicit Class_802A9B18(s32 id);

    virtual ~Class_802A9B18() {}

    const void* records;
    bool Empty() const;
    u32 Count() const;
    Class_802A9B30 At(u32 index) const;
};

struct Class_802A9B3C {
    virtual ~Class_802A9B3C() {}

    u32 count;
    u32 indices[16];

    const u32& At(u32 i) const {
        return indices[i];
    }

    Class_802A9B3C() : count(0) {}
};

struct Class_802A8E9C {
    explicit Class_802A8E9C(s32 location);

    virtual ~Class_802A8E9C() {}

    const void* record;
};

#endif

struct ActionPair {
    u8 first;
    u8 second;
};

union PairData {
    ActionPair pair;
    u16 packed;
};

struct ActionArgs {
    s32 type;
    ActionPair pair;
    u8 data[0x12];

    ActionArgs() : type(0) {}

    explicit ActionArgs(const PairData& value) : type(4) {
        PairData local = value;
        pair = local.pair;
    }
};

extern "C" {
PairData* MakeResidentActionPair(PairData*, u8, u8);
extern u32 lbl_80346D60;
extern u32 lbl_80346D64;
extern u32 lbl_80346D68;
#ifndef AWL_HOST
extern void* gSaveGame;
void ConstructEmptyResidentAction(void*, Resident*);
bool IsResidentInView(Resident*);
#endif
ResidentSave* GetResidentSave(Resident*);
s32 GetResidentModelVariant(Resident*);
void SetResidentModelVariant(Resident*, s32);
void SetResidentMotionState(Resident*, s32);
#ifdef AWL_HOST
bool CheckResidentMotionCondition(ResidentMode*, u32);
s32 GetResidentVariantForMotionBank(ActionState*, s32);
u8 SetResidentActionSequence(ResidentSave*, u8);
#else
void ClearResidentLocationCandidates(Class_802A9B3C*);
Class_802A9B3C* AppendResidentMotionRuleCandidate(Class_802A9B3C*, const u32*);
bool TestResidentLocationFlag(const Class_802A8E9C*, const u32*);
bool CheckResidentMotionCondition(void*, u32);
s32 GetResidentVariantForMotionBank(s32, s32);
u8 SetResidentActionSequence(ResidentSave*, u32);
#endif
s32 GetResidentMotionBank(s32, s32);
void* ReplaceResidentAction(s32, void*, void*, void*);
}

#ifdef AWL_HOST
typedef ResidentMode Class_802A9B48;

static s32 MotionVariant(s32 actor, const ResidentMotion::Rule& rule) {
    return GetResidentVariantForMotionBank(NULL, GetResidentMotionBank(actor, rule.variant));
}

static bool AllowsLocation(const ResidentMotion::Schedule& schedule, const ResidentMotion::Rule& rule,
                           s32 location) {
    using namespace ResidentMotion;
    const u32 area = rule.flags & (LocationFlag0 | LocationFlag1);
    if (rule.flags & CheckLocations) {
        bool listed = false;
        for (u32 i = 0; i < rule.locationCount; ++i) {
            if (schedule.locations[rule.firstLocation + i] == location) {
                listed = true;
                break;
            }
        }
        // A rule that selects an area excludes the locations in its list.
        if (area ? listed : !listed) return false;
    }
    const u8 mask = residentLocations[location].profileFlags[0];
    if (area == LocationFlag0) return (mask & ResidentLocationData::Inside) != 0;
    if (area == LocationFlag1) return (mask & ResidentLocationData::Outside) != 0;
    return true;
}

static bool SelectSequence(ResidentMode* mode, ResidentSave* save, const ResidentMotion::Schedule& schedule,
                           s32 current) {
    using namespace ResidentMotion;
    if (save->location < 0 || save->location >= 194 || !schedule.count) return false;
    const u32 chapter = gClock->Chapter();
    const s32 spouse = gSaveGame->spouse;
    u32 candidates[16];
    u32 count = 0;
    for (u32 i = 0; i < schedule.count; ++i) {
        const Rule& rule = schedule.rules[i];
        if (!(rule.chapterMask & (1U << chapter)) || !AllowsLocation(schedule, rule, save->location)) continue;
        if ((rule.flags & CheckCondition) && !CheckResidentMotionCondition(mode, rule.condition)) continue;
        if ((rule.flags & (Spouse2 | Spouse3 | Spouse4)) &&
            !(spouse == 2 && (rule.flags & Spouse2)) && !(spouse == 3 && (rule.flags & Spouse3)) &&
            !(spouse == 4 && (rule.flags & Spouse4))) continue;
        if (current != -1 && MotionVariant(mode->resident->id, rule) != current) continue;
        if (count < 16) candidates[count++] = i;
    }
    const u32 first = lbl_80346D68;
    if (count <= first) return false;
    SetResidentActionSequence(save, candidates[first + NextRandom() % (count - first)]);
    return true;
}
#else
struct Class_802A9B48 {
    s32 type;
    virtual ~Class_802A9B48();
    Resident* resident;

    Class_802A9B48(s32 kind, Resident* actor) : type(kind), resident(actor) {
        ConstructEmptyResidentAction(&Field<u8>(resident, 0x1B8), resident);
        ConstructEmptyResidentAction(&Field<u8>(resident, 0x2D8), resident);
        ConstructEmptyResidentAction(&Field<u8>(resident, 0x2B8), resident);
    }
};

#endif

struct Class_802A9AFC : Class_802A9B48 {
    explicit Class_802A9AFC(Resident* actor);
    virtual ~Class_802A9AFC();
    bool restore;
    s32 saved;
};

static inline s32 GetActorId(const Resident* actor) {
    return actor->id;
}

Class_802A9AFC::Class_802A9AFC(Resident* actor)
    : Class_802A9B48(3, actor), restore(false), saved(-1) {
    s32 id;
    ResidentSave* save = GetResidentSave(resident);
    id = GetActorId(resident);
#ifdef AWL_HOST
    const ResidentMotion::Schedule& choices = residentMotion[RoomActors::Slot(id)];
    const s32 location = save->location;
    const s32 current = GetResidentModelVariant(resident);
    const bool selected = SelectSequence(this, save, choices, current);
#else
    Class_802A9B18 choices(id);
    LocationId location = static_cast<LocationId>(save->location);
    IsResidentInView(resident);
    s32 current = GetResidentModelVariant(resident);
    bool selected = false;
    if (!choices.Empty()) {
        u32 chapter = gClock->Chapter();
        IsResidentInView(resident);
        Class_802A9B3C candidates;
        ClearResidentLocationCandidates(&candidates);
        for (u32 i = 0; i < choices.Count(); ++i) {
            Class_802A9B30 choice(choices.At(i));
            if (!choice.InChapter(chapter)) {
                continue;
            }
            bool first = choice.HasFlag(1);
            bool second = choice.HasFlag(2);
            if (choice.HasFlag(0)) {
                if (second || first) {
                    if (choice.HasLocation(location)) {
                        continue;
                    }
                } else if (!choice.HasLocation(location)) {
                    continue;
                }
            }
            Class_802A8E9C place(location);
            if (first && !second && !TestResidentLocationFlag(&place, &lbl_80346D60)) {
                continue;
            }
            if (second && !first && !TestResidentLocationFlag(&place, &lbl_80346D64)) {
                continue;
            }
            if (choice.HasFlag(3) && !CheckResidentMotionCondition(this, choice.Condition())) {
                continue;
            }
            bool forTwo = choice.HasFlag(4);
            bool forThree = choice.HasFlag(5);
            bool forFour = choice.HasFlag(6);
            if (forTwo || forThree || forFour) {
                s32 spouse = Field<s32>(gSaveGame, 0x27E54);
                bool two = forTwo && spouse == 2;
                bool three = forThree && spouse == 3;
                bool four = forFour && spouse == 4;
                if (!two && !three && !four) {
                    continue;
                }
            }
            s32 variant = GetResidentVariantForMotionBank(id, GetResidentMotionBank(id, choice.Variant()));
            if (current != -1 && variant != current) {
                continue;
            }
            if (candidates.count < 16) {
                AppendResidentMotionRuleCandidate(&candidates, &i);
            }
        }
        if (candidates.count) {
            u32 last = candidates.count - 1;
            u32 first = lbl_80346D68;
            u32 index = first + NextRandom() % (last - first + 1);
            SetResidentActionSequence(save, candidates.At(index));
            selected = true;
        }
    }

#endif

    switch (id) {
    case 14:
        if (location == 0x56) {
            SetResidentMotionState(resident, 6);
        }
        break;
    case 17:
        if (location == 0x55) {
            SetResidentMotionState(resident, 6);
        }
        break;
    case 22:
        if (location == 0x7C) {
            SetResidentMotionState(resident, 7);
        }
        break;
    case 23:
        if (location == 0x7D) {
            SetResidentMotionState(resident, 7);
        }
        break;
    }

#ifdef AWL_HOST
    if (!selected) {
        Start(1);
    } else {
        const s32 next = MotionVariant(id, choices.rules[save->actionSequence]);
#else
    if (!selected) {
        ActionArgs args;
        ReplaceResidentAction(1, &Field<u8>(resident, 0x1B8), resident, &args);
    } else {
        ResidentSave* data = GetResidentSave(resident);
        Class_802A9B30 choice(choices.At(Field<u8>(data, 0x26)));
        s32 next = GetResidentVariantForMotionBank(id, GetResidentMotionBank(id, choice.Variant()));
#endif
        if (current != next) {
            SetResidentModelVariant(resident, next);
            restore = true;
            saved = current;
        }
#ifdef AWL_HOST
        PairData options = {};
        ActionArgs args(options);
        ReplaceResidentAction(10, resident->mainStorage, resident, &args);
#else
        PairData options;
        MakeResidentActionPair(&options, 0, 0);
        ActionArgs args(options);
        ReplaceResidentAction(10, &Field<u8>(resident, 0x1B8), resident, &args);
#endif
    }
}
