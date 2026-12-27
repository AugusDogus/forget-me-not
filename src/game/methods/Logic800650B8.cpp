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

struct ActionPair {
    u8 first;
    u8 second;
};

union PairData {
    ActionPair pair;
    u16 packed;
};

struct ActionEntry {
    u8 flag;
    ActionData data;
};

union ActionEntryData {
    ActionEntry entry;
    u32 words[5];
};

struct ActionArgs {
    s32 type;

    union {
        ActionPair pair;
        ActionTarget target;
        ActionEntry entry;
    };

    ActionArgs() : type(0) {}

    explicit ActionArgs(const ActionTargetData& data) : type(1) {
        ActionTargetData local = data;
        target = local.target;
    }

    explicit ActionArgs(const PairData& data) : type(4) {
        PairData local = data;
        pair = local.pair;
    }

    explicit ActionArgs(const ActionEntryData& data) : type(9) {
        ActionEntryData local = data;
        entry = local.entry;
    }
};

extern "C" {
void* ReplaceResidentAction(s32, void*, void*, void*);
}

#include "game/RoomActors.h"
#ifdef AWL_HOST
#include "game/ResidentAction.h"
#include "game/SaveGame.h"
#endif

extern "C" {
extern const ActionData defaultResidentActionData;
extern void* gEventManager;
#ifndef AWL_HOST
extern void* gSaveGame;
#endif
bool IsChildActionCounterActive(RoomActors*);
bool TryStartMatchingEvent(void*, s32, s32, s32);
#ifdef AWL_HOST
ActionTargetData* MakeResidentActionTarget(ActionTargetData*, s16, bool, bool, bool, bool,
                                            const ActionData&);
#else
ActionTargetData MakeResidentActionTarget(s32, bool, bool, bool, bool, const ActionData&);
#endif

static inline s32 TryTarget(void* self, s32 target) {
#ifdef AWL_HOST
    Resident* resident = static_cast<ResidentAction*>(self)->resident;
    s32 actor = resident->id;
#else
    s32 actor = Field<Resident*>(self, 8)->id;
#endif
    if (target == 0 && TryStartMatchingEvent(gEventManager, 2, actor, 0)) {
        return 0;
    }
    RoomActors* actors = roomActors;
    bool blocked = actors->Blocked(actor);
    switch (actor) {
    case 1:
        if (target != 0 && (IsChildActionCounterActive(actors) || blocked)) {
            return 0;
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
                return 0;
            }
            break;
        }
    default:
        if (blocked) {
            return 0;
        }
        break;
    }
#ifdef AWL_HOST
    ActionTargetData action;
    MakeResidentActionTarget(&action, target, true, false, true, false, defaultResidentActionData);
    ActionArgs args(action);
    ReplaceResidentAction(7, resident->secondaryStorage, resident, &args);
#else
    ActionArgs args(MakeResidentActionTarget(target, true, false, true, false, defaultResidentActionData));
    u8* resident = Field<u8*>(self, 8);
    ReplaceResidentAction(7, resident + 0x2D8, resident, &args);
#endif
    return 1;
}

s32 TryStartChildPlayerInteraction(void* self, s32 target) {
#ifdef AWL_HOST
    Resident* resident = static_cast<ResidentAction*>(self)->resident;
    s32 id = resident->id;
#else
    s32 id = Field<Resident*>(self, 8)->id;
#endif
    if (id == 1 && target == 0) {
        if (roomActors->Blocked(id)) {
            return TryTarget(self, target);
        }
        ActionArgs args;
#ifdef AWL_HOST
        ReplaceResidentAction(25, resident->secondaryStorage, resident, &args);
#else
        u8* resident = Field<u8*>(self, 8);
        ReplaceResidentAction(25, resident + 0x2D8, resident, &args);
#endif
        return 1;
    }
    return 0;
}
}
