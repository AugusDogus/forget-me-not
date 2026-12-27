#include "game/Field.h"
#include "game/Random.h"
#include "game/RoomActors.h"

#ifdef AWL_HOST
#include "game/FieldEvent.h"
#include "game/ResidentSequence.h"
#include "game/ResidentTarget.h"

struct ActionArgs {
    s32 type;
    ResidentTarget target;
};

extern "C" {
void* ReplaceResidentAction(s32, void*, void*, void*);
s32 ResolveActorSlot(s32);
extern const ResidentPlaybackMode defaultResidentActionData;

s32 HandleResidentTargetActionEvent(ResidentTargetAction* self, const FieldStateEvent& event) {
    if (event.kind == 6) {
        Resident* actor = self->resident;
        const s32 target = ResolveActorSlot(event.field00);
        if (target < 0 || target >= 65) return 3;
        ActionArgs args = {1, {static_cast<s16>(target), static_cast<u8>((self->target.flags & 3) | 12),
                               defaultResidentActionData}};
        void* storage = (args.target.flags & 1) ? actor->secondaryStorage : actor->mainStorage;
        ReplaceResidentAction(7, storage, actor, &args);
        return 0;
    }
    if (event.kind == 28 && event.data == 0x10000000) return self->active ? 1 : 3;
    return HandleResidentTargetEvent(self, event, (self->target.flags & 2) != 0);
}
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

struct ActionArgs {
    s32 type;
    ActionTarget target;

    explicit ActionArgs(const ActionTargetData& data) : type(1) {
        ActionTargetData local = data;
        target = local.target;
    }
};

extern "C" {
void* ReplaceResidentAction(s32, void*, void*, void*);
extern const ActionTargetData emptyResidentActionTarget;
extern const u8 residentTargetRestoreMotionFlag;
extern const u8 residentScheduledTargetFlag;
extern const u8 residentTargetActivationFlag;
extern const u8 childTargetLookAtFlag;
}

static inline bool HasFlag(u8 flags, u32 bit) {
    return (flags & bit) != 0;
}

static inline ActionTargetData MakeTarget(s32 id, s32 first, u32 second, u32 third, u32 fourth,
                                          const ActionData& data) {
    ActionTargetData value = emptyResidentActionTarget;
    value.target.id = id;
    u32 flags = 0;
    if (first) {
        flags |= residentTargetRestoreMotionFlag;
    }
    if (second) {
        flags |= residentScheduledTargetFlag;
    }
    if (third) {
        flags |= residentTargetActivationFlag;
    }
    if (fourth) {
        flags |= childTargetLookAtFlag;
    }
    value.target.flags = flags;
    value.target.data = data;
    return value;
}

extern "C" {
extern const ActionData defaultResidentActionData;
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

extern "C" s32 HandleResidentTargetActionEvent(void* self, const ActionEvent& event) {
    s32 target = ResolveActorSlot(event.location);
    switch (event.type) {
    case 6: {
        u8 flags = Field<u8>(self, 0xE);
        u8* storage = flags & 1 ? Field<u8*>(self, 8) + 0x2D8 : Field<u8*>(self, 8) + 0x1B8;
        bool second = (flags >> 1) & 1;
        ActionTargetData value = MakeTarget(target, flags & 1, second, true, true, defaultResidentActionData);
        ActionArgs args(value);
        ReplaceResidentAction(7, storage, Field<void*>(self, 8), &args);
        return 0;
    }
    case 28:
        if (event.option == 0x10000000) {
            s32 result = 3;
            if (Field<bool>(self, 0x40)) {
                result = 1;
            }
            return result;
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
