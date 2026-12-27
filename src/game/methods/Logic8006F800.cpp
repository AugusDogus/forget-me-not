#include "game/RoomActors.h"
#include "game/Field.h"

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

    ActionArgs() : type(0) {}

    explicit ActionArgs(const ActionTargetData& data) : type(1) {
        ActionTargetData local = data;
        target = local.target;
    }
};

struct ActionDetails {
    u32 values[8];
};

struct ActionEvent {
    s32 sender;
    s32 type;

    union {
        s32 option;
        const ActionDetails* details;
    };
};

extern "C" {
void* ReplaceResidentAction(s32, void*, void*, void*);
extern const ActionData defaultResidentActionData;
extern const ActionTargetData emptyResidentActionTarget;
extern const u8 residentTargetRestoreMotionFlag;
extern const u8 residentTargetActivationFlag;
extern void* gEventManager;
extern void* gSaveGame;
bool TryStartMatchingEvent(void*, s32, s32, s32);
void RestoreResidentPlacement(Resident*, const ActionDetails&);
}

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

static inline bool TryTarget(void* self) {
    s32 id = Field<Resident*>(self, 8)->id;
    if (TryStartMatchingEvent(gEventManager, 2, id, 0)) {
        return false;
    }
    bool blocked = roomActors->Blocked(id);
    switch (id) {
    case 1:
        break;
    case 2:
    case 3:
    case 4:
        if (id == Field<s32>(gSaveGame, 0x27E54)) {
            break;
        }
    default:
        if (blocked) {
            return false;
        }
        break;
    }
    u8* storage = Field<u8*>(self, 8) + 0x2D8;
    ActionTargetData data = MakeActionTargetData(0);
    ActionArgs args(data);
    ReplaceResidentAction(7, storage, Field<Resident*>(self, 8), &args);
    return true;
}

extern "C" s32 HandleChildCarryEvent(void* self, const ActionEvent& event) {
    switch (event.type) {
    case 6:
        if (event.sender == 1) {
            TryTarget(self);
            return 0;
        }
        break;
    case 16: {
        ActionArgs args;
        u8* resident = Field<u8*>(self, 8);
        ReplaceResidentAction(28, resident + 0x1B8, resident, &args);
        ActionDetails details = *event.details;
        RestoreResidentPlacement(Field<Resident*>(self, 8), details);
        return 0;
    }
    }
    return 3;
}
