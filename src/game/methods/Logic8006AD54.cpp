#include "game/Field.h"

#ifdef AWL_HOST
#include "game/FieldEvent.h"
#include "game/ResidentRoute.h"
#include "game/ResidentSequence.h"
#include "game/SaveGame.h"
typedef ResidentPlaybackMode ActionData;
#else
struct ActionData {
    s32 kind;
    s32 values[3];
};
#endif

struct ActionTarget {
    s16 id;
    u8 flags;
    ActionData data;
};

union ActionTargetData {
    ActionTarget target;
    u32 words[5];
};

struct ActionEntry {
    u8 flag;
    u16 id;
    ActionData data;
};

union ActionEntryData {
    ActionEntry entry;
    u32 words[5];
};

struct ActionArgs {
    s32 type;

    union {
        ActionTarget target;
        ActionEntry entry;
    };

    ActionArgs() : type(0) {}

    explicit ActionArgs(const ActionTargetData& data) : type(1) {
        ActionTargetData local = data;
        target = local.target;
    }

    explicit ActionArgs(const ActionEntryData& data) : type(6) {
        ActionEntryData local = data;
        entry = local.entry;
    }
};

extern "C" {
void* ReplaceResidentAction(s32, void*, void*, void*);
}

#include "game/RoomActors.h"
#include "game/Random.h"

extern "C" {
extern const ActionData defaultResidentActionData;
extern void* gEventManager;
#ifndef AWL_HOST
extern void* gSaveGame;
#endif
bool IsChildActionCounterActive(RoomActors*);
bool TryStartMatchingEvent(void*, s32, s32, s32);
extern const ActionTargetData emptyResidentActionTarget;
extern const ActionEntryData emptyResidentActionEntry;
extern const u8 residentTargetRestoreMotionFlag;
extern const u8 residentScheduledTargetFlag;
extern const u8 residentTargetActivationFlag;
extern u32 childTargetChanceMin, childTargetChanceMax, childTargetMoodMin, childTargetMoodMax;
extern u32 childTargetProfileMin, childTargetProfileMax, childTargetSmallLossMin, childTargetSmallLossMax;
extern u32 childTargetLargeLossMin, childTargetLargeLossMax;
s32 ResolveActorSlot(s32);
ResidentSave* GetResidentSave(Resident*);
s32 ResidentProfileValue(ResidentSave*, s32);
#ifndef AWL_HOST
void SetResidentMood(ResidentSave*, s32);
#endif
void ChangeResidentActivity(Resident*, s32);
#ifdef AWL_HOST
s32 TryStartChildPlayerInteraction(void*, s32);
#else
bool TryStartChildPlayerInteraction(void*, s32);
#endif
}

struct ActionEvent {
    s32 location;
    s32 type;
    s32 option;
};

static inline ActionTargetData MakeActionTargetData(s32 target, u32 active) {
    ActionTargetData data = emptyResidentActionTarget;
    data.target.id = target;
    u32 flags = 0;
    flags |= residentTargetRestoreMotionFlag;
    if (active) {
        flags |= residentScheduledTargetFlag;
    }
    flags |= residentTargetActivationFlag;
    data.target.flags = flags;
    data.target.data = defaultResidentActionData;
    return data;
}

#ifndef AWL_HOST
static inline s32 GetId(void* self) {
    return Field<Resident*>(self, 8)->id;
}
#endif

#ifdef AWL_HOST
static inline bool TryTarget(ResidentAction* self, s32 target, const ActionEvent& event, bool active) {
    if (target < 0 || target >= 65) return false;
    Resident* resident = self->resident;
    s32 option = event.option;
    s32 actor = resident->id;
#else
static inline bool TryTarget(void* self, s32 target, const ActionEvent& event) {
    u32 active = Field<u8>(self, 0xC) & 1;
    s32 option = event.option;
    s32 actor = GetId(self);
#endif
    if (target == 0 && TryStartMatchingEvent(gEventManager, 2, actor, 0)) {
        return false;
    }
    RoomActors* actors = roomActors;
    bool blocked = actors->Blocked(actor);
    switch (actor) {
    case 1:
        if (target == 0) {
            if (option == -1) {
                ActionEntryData data = emptyResidentActionEntry;
                data.entry.flag = 0;
                data.entry.id = 0;
#ifdef AWL_HOST
                data.entry.data = static_cast<const ResidentPlaybackMode&>(*resident);
                ActionArgs args(data);
                ReplaceResidentAction(18, resident->secondaryStorage, resident, &args);
#else
                data.entry.data = Field<ActionData>(Field<Resident*>(self, 8), 0x120);
                ActionArgs args(data);
                u8* resident = Field<u8*>(self, 8);
                ReplaceResidentAction(18, resident + 0x2D8, resident, &args);
#endif
                return true;
            }
        } else if (IsChildActionCounterActive(actors) || blocked) {
            return false;
        }
        break;
    case 2:
    case 3:
    case 4:
#ifdef AWL_HOST
        if (actor == gSaveGame->spouse) {
#else
        if (actor == Field<s32>(gSaveGame, 0x27E54)) {
#endif
            if (target != 0 && blocked) {
                return false;
            }
            break;
        }
    default:
        if (blocked) {
            return false;
        }
        break;
    }
#ifndef AWL_HOST
    u8* storage = Field<u8*>(self, 8) + 0x2D8;
#endif
    ActionTargetData data = MakeActionTargetData(target, active);
    ActionArgs args(data);
#ifdef AWL_HOST
    ReplaceResidentAction(7, resident->secondaryStorage, resident, &args);
#else
    ReplaceResidentAction(7, storage, Field<Resident*>(self, 8), &args);
#endif
    return true;
}

static inline u32 RandomRange(const u32& first, const u32& end) {
    return first + NextRandom() % (end - first + 1);
}

static inline bool HandleFirst(void* self, s32 target) {
#ifdef AWL_HOST
    Resident* resident = static_cast<ResidentAction*>(self)->resident;
#else
    Resident* resident = Field<Resident*>(self, 8);
#endif
    if (resident->id == 1 && target == 0) {
        u32 value;
        ResidentSave* save;
        s32 chance;
        save = GetResidentSave(resident);
        chance = ResidentProfileValue(save, 0) * 90 / 100 + 10;
        if (chance >= static_cast<s32>(RandomRange(childTargetChanceMin, childTargetChanceMax))) {
            u32 threshold = RandomRange(childTargetMoodMin, childTargetMoodMax);
#ifdef AWL_HOST
            value = save->mood;
#else
            value = Field<u8>(save, 7);
#endif
            if (value >= threshold) {
                s32 amount;
                if (chance >= static_cast<s32>(RandomRange(childTargetProfileMin, childTargetProfileMax))) {
                    amount = RandomRange(childTargetSmallLossMin, childTargetSmallLossMax);
                } else {
                    amount = RandomRange(childTargetLargeLossMin, childTargetLargeLossMax);
                }
                s32 next = value - amount;
                if (next < 0) {
                    next = 0;
                }
                SetResidentMood(save, next);
            }
        }
#ifdef AWL_HOST
        ChangeResidentActivity(resident, 8);
#else
        ChangeResidentActivity(Field<Resident*>(self, 8), 8);
#endif
        return true;
    }
    return false;
}

#ifdef AWL_HOST
extern "C" s32 HandleResidentWaypointWalkEvent(ResidentWalk* self, const FieldStateEvent& message) {
    return HandleResidentTargetEvent(self, message, (self->action.flags & 1) != 0);
}

s32 HandleResidentTargetEvent(ResidentAction* self, const FieldStateEvent& message, bool scheduled) {
    const ActionEvent event = {static_cast<s32>(message.field00), message.kind, static_cast<s32>(message.data)};
#else
extern "C" s32 HandleResidentWaypointWalkEvent(void* self, const ActionEvent& event) {
#endif
    s32 target = ResolveActorSlot(event.location);
    switch (event.type) {
    case 6:
#ifdef AWL_HOST
        if (TryTarget(self, target, event, scheduled)) {
#else
        if (TryTarget(self, target, event)) {
#endif
            return 0;
        }
        break;
    case 12:
        if (HandleFirst(self, target)) {
            return 0;
        }
        break;
    case 13:
        if (TryStartChildPlayerInteraction(self, target)) {
            return 0;
        }
        break;
    }
    return 3;
}
