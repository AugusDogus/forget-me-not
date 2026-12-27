#include "game/Field.h"

#ifdef AWL_HOST
#include "game/ResidentSequence.h"

extern "C" s32 HandleResidentRoomPartnerSearchEvent(ResidentAction* self, const FieldStateEvent& event) {
    return HandleResidentTargetEvent(self, event, true);
}
#else
struct ActionData {
    s32 kind;
    s32 values[3];
};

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
extern void* gSaveGame;
bool IsChildActionCounterActive(RoomActors*);
bool TryStartMatchingEvent(void*, s32, s32, s32);
extern const ActionTargetData emptyResidentActionTarget;
extern const ActionEntryData emptyResidentActionEntry;
extern const u8 residentTargetRestoreMotionFlag;
extern const u8 residentTargetActivationFlag;
extern u32 childTargetChanceMin, childTargetChanceMax, childTargetMoodMin, childTargetMoodMax;
extern u32 childTargetProfileMin, childTargetProfileMax, childTargetSmallLossMin, childTargetSmallLossMax;
extern u32 childTargetLargeLossMin, childTargetLargeLossMax;
s32 ResolveActorSlot(s32);
ResidentSave* GetResidentSave(Resident*);
s32 ResidentProfileValue(ResidentSave*, s32);
void SetResidentMood(ResidentSave*, s32);
void ChangeResidentActivity(Resident*, s32);
bool TryStartChildPlayerInteraction(void*, s32);
}

struct ActionEvent {
    s32 location;
    s32 type;
    s32 option;
};

static inline ActionTargetData MakeActionTargetData(s32 target) {
    ActionTargetData data = emptyResidentActionTarget;
    data.target.id = target;
    u32 flags = 0;
    flags |= residentTargetRestoreMotionFlag;
    flags |= residentTargetActivationFlag;
    data.target.flags = flags;
    data.target.data = defaultResidentActionData;
    return data;
}

static inline s32 GetId(void* self) {
    return Field<Resident*>(self, 8)->id;
}

static inline bool TryTarget(void* self, s32 target, const ActionEvent& event) {
    s32 option = event.option;
    s32 actor = GetId(self);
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
                data.entry.data = Field<ActionData>(Field<Resident*>(self, 8), 0x120);
                ActionArgs args(data);
                u8* resident = Field<u8*>(self, 8);
                ReplaceResidentAction(18, resident + 0x2D8, resident, &args);
                return true;
            }
        } else if (IsChildActionCounterActive(actors) || blocked) {
            return false;
        }
        break;
    case 2:
    case 3:
    case 4:
        if (actor == Field<s32>(gSaveGame, 0x27E54)) {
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
    u8* storage = Field<u8*>(self, 8) + 0x2D8;
    ActionTargetData data = MakeActionTargetData(target);
    ActionArgs args(data);
    ReplaceResidentAction(7, storage, Field<Resident*>(self, 8), &args);
    return true;
}

static inline u32 RandomRange(const u32& first, const u32& end) {
    return first + NextRandom() % (end - first + 1);
}

static inline bool HandleFirst(void* self, s32 target) {
    Resident* resident = Field<Resident*>(self, 8);
    if (resident->id == 1 && target == 0) {
        u32 value;
        ResidentSave* save;
        s32 chance;
        save = GetResidentSave(resident);
        chance = ResidentProfileValue(save, 0) * 90 / 100 + 10;
        if (chance >= static_cast<s32>(RandomRange(childTargetChanceMin, childTargetChanceMax))) {
            u32 threshold = RandomRange(childTargetMoodMin, childTargetMoodMax);
            value = Field<u8>(save, 7);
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
        ChangeResidentActivity(Field<Resident*>(self, 8), 8);
        return true;
    }
    return false;
}

extern "C" s32 HandleResidentRoomPartnerSearchEvent(void* self, const ActionEvent& event) {
    s32 target = ResolveActorSlot(event.location);
    switch (event.type) {
    case 6:
        if (TryTarget(self, target, event)) {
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
#endif
