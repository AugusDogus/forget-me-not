#include "game/Field.h"
#include "game/ResidentAction.h"
#include "game/RoomActors.h"
#include "game/Random.h"
#ifdef AWL_HOST
#include "game/FieldEvent.h"
#include "game/ResidentChild.h"
#endif

struct Class_802A8E0C {
    explicit Class_802A8E0C(s32 id);

    virtual ~Class_802A8E0C() {}

    s32 id;
    const void* entry;
};

extern "C" {
extern u32 lbl_80346E08, lbl_80346E0C;
bool IsPlayerNearResident(void*);
void EndResidentWaitForPlayer(void*);
ResidentSave* GetResidentSave(Resident*);
s32 ResidentProfileValue(ResidentSave*, s32);
s32 ReadFirstResidentTraitScore(const Class_802A8E0C*);

#ifdef AWL_HOST
s32 TryEndChildWaitForPlayer(ChildWaitAction* self) {
    if (self->elapsed > 300 || !IsPlayerNearResident(self)) {
        EndResidentWaitForPlayer(self);
        return 1;
    }
    if (self->elapsed > 120) {
        Class_802A8E0C profile(self->resident->id);
        ResidentSave* save = GetResidentSave(self->resident);
        s32 chance = (ReadFirstResidentTraitScore(&profile) + ResidentProfileValue(save, 0) + save->mood) / 3;
        u32 low = lbl_80346E08;
        if (chance <= static_cast<s32>(low + NextRandom() % (lbl_80346E0C - low + 1))) {
            EndResidentWaitForPlayer(self);
            return 1;
        }
    }
    return 0;
}
#else
s32 TryEndChildWaitForPlayer(void* self) {
    s32 chance;
    if (Field<u16>(self, 0x20) > 300 || !IsPlayerNearResident(self)) {
        EndResidentWaitForPlayer(self);
        return 1;
    }
    if (Field<u16>(self, 0x20) > 120) {
        Class_802A8E0C profile(Field<Resident*>(self, 8)->id);
        ResidentSave* save = GetResidentSave(Field<Resident*>(self, 8));
        s32 value = Field<u8>(save, 7);
        s32 points = ResidentProfileValue(save, 0);
        s32 trait = ReadFirstResidentTraitScore(&profile);
        chance = points + value;
        chance = (trait + chance) / 3;
        u32 low = lbl_80346E08;
        if (chance <= static_cast<s32>(low + NextRandom() % (lbl_80346E0C - low + 1))) {
            EndResidentWaitForPlayer(self);
            return 1;
        }
    }
    return 0;
}
#endif
}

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

union OptionData {
    s32 option;
    u32 value;
};

struct ActionArgs {
    s32 type;

    union {
        ActionTarget target;
        s32 option;
    };

    explicit ActionArgs(s32 id) {
        OptionData local;
        OptionData data;
        data.option = id;
        type = 7;
        local = data;
        option = local.option;
    }

    ActionArgs() : type(0) {}

    explicit ActionArgs(const ActionTargetData& data) : type(1) {
        ActionTargetData local = data;
        target = local.target;
    }
};

#ifdef AWL_HOST
extern "C" void* ReplaceResidentAction(s32, void*, void*, void*);

extern "C" s32 HandleInteractiveChildHoldEvent(ResidentAction* self, const FieldStateEvent& event) {
    s32 option;
    switch (event.kind) {
    case 6:
        if (event.field00 != 1 || static_cast<s32>(event.data) != -2)
            return HandleCarriedChildEvent(self, event, true);
        option = 4;
        break;
    case 9:
        option = 2;
        break;
    case 19:
        option = 1;
        break;
    case 15:
        option = 3;
        break;
    default:
        return HandleCarriedChildEvent(self, event, true);
    }
    ActionArgs args(option);
    Resident* child = self->resident;
    ReplaceResidentAction(23, child->secondaryStorage, child, &args);
    return 0;
}
#else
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

extern "C" s32 HandleInteractiveChildHoldEvent(void* self, const ActionEvent& event) {
    switch (event.type) {
    case 6:
        if (event.sender == 1) {
            if (event.option == -2) {
                ActionArgs args(4);
                u8* resident = Field<u8*>(self, 8);
                ReplaceResidentAction(23, resident + 0x2D8, resident, &args);
                return 0;
            }
            if (TryTarget(self)) {
                return 0;
            }
        }
        break;
    case 9: {
        ActionArgs args(2);
        u8* resident = Field<u8*>(self, 8);
        ReplaceResidentAction(23, resident + 0x2D8, resident, &args);
        return 0;
    }
    case 19: {
        ActionArgs args(1);
        u8* resident = Field<u8*>(self, 8);
        ReplaceResidentAction(23, resident + 0x2D8, resident, &args);
        return 0;
    }
    case 15: {
        ActionArgs args(3);
        u8* resident = Field<u8*>(self, 8);
        ReplaceResidentAction(23, resident + 0x2D8, resident, &args);
        return 0;
    }
    case 16: {
        ActionArgs args;
        u8* resident = Field<u8*>(self, 8);
        ReplaceResidentAction(24, resident + 0x1B8, resident, &args);
        ActionDetails details = *event.details;
        RestoreResidentPlacement(Field<Resident*>(self, 8), details);
        return 0;
    }
    }
    return 3;
}
#endif

extern "C" void PlayResidentIndexedMotion(Resident*, s32, s32);

struct Class_802A9480 : ResidentAction {
    virtual ~Class_802A9480();
    bool Handle(u32 flags);
    bool Change(u32 flags);
    bool Interrupt(u32 flags);
    s32 Event(void* event);
    void Query(void* result);
};

Class_802A9480::~Class_802A9480() {
    PlayResidentIndexedMotion(resident, 38, 0);
}
