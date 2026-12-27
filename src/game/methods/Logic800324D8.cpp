#include "game/Directions.h"
#include "game/Field.h"
#include "game/MapWorld.h"
#include "game/Item.h"
#include "game/RoomActors.h"

struct ItemPlacement {
    Vec position;
    Vec direction;
    f32 angle;
};

extern "C" {
u8 IsPutDownPositionClear(s32, const Vec*, const Vec*);

void FindPlayerItemDropPose(void* self, ItemPlacement* out) {
    Mtx rotation;
    Vec direction;
    Vec position;
    for (int i = 0; i < 20; ++i) {
        f32 radians = i * (3.14159265f * ((i & 1) ? -1 : 1)) / 20.0f;
        PSMTXRotRad(rotation, 'y', radians);
        PSMTXMultVecSR(rotation, &Field<Vec>(self, 0x58), &direction);
        PSVECScale(&direction, &position, 0.5f);
        PSVECAdd(&Field<Vec>(self, 0x4C), &direction, &position);
        if (IsPutDownPositionClear(Field<s32>(self, 0x64), &position, &direction)) {
            out->position = position;
            out->direction = direction;
            out->angle = 0.0f;
            out->position.y = gMapWorld->GroundHeight(&out->position);
            return;
        }
    }

    Vec fallback = {0.2f, 0.0f, 0.0f};
    position = fallback;
    PSVECAdd(&Field<Vec>(self, 0x4C), &position, &out->position);
    out->direction = unitZ;
    out->angle = 0.0f;
}
}

struct ActionParams {
    s32 action;
    s32 expression;
    s32 direction;
};

extern "C" {
void ChangePlayerState(void*, s32);
void ApplyHungerMoodPenalty(void*);
u8 HasPlayerReachedAwakeLimit(void*);
u8 CheckPlayerSleepinessWarning(void*);
void AcknowledgePlayerSleepinessWarning(void*);
u8 IsPlayerStaminaCritical(void*);
u8 CheckPlayerStaminaWarning20(void*);
u8 CheckPlayerStaminaWarning40(void*);
u8 CheckPlayerHungerWarning(void*);
u8 CheckPlayerCriticalHungerWarning(void*);
static const ActionParams actionParams[7] = {
    {18, 0, 38}, {19, 0, 10}, {20, 0, 7}, {21, 0, 38}, {22, 0, 38}, {23, 0, 9}, {24, 0, 9},
};

s32 TryEnterPlayerConditionState(void* self, s32 state0, s32 state1, s32 state2, s32 state3, s32 state4, s32 state5,
                s32 state6) {
    const s32 disabled = 0xF3;
    s32 changed = 1;
    if (state0 != disabled && HasPlayerReachedAwakeLimit(Field<void*>(self, 0x135C))) {
        ChangePlayerState(self, state0);
    } else if (state1 != disabled && CheckPlayerSleepinessWarning(Field<void*>(self, 0x135C))) {
        Field<ActionParams>(self, 0x1498) = actionParams[1];
        ChangePlayerState(self, state1);
        AcknowledgePlayerSleepinessWarning(Field<void*>(self, 0x135C));
    } else if (state2 != disabled && IsPlayerStaminaCritical(Field<void*>(self, 0x135C))) {
        Field<ActionParams>(self, 0x1498) = actionParams[2];
        ChangePlayerState(self, state2);
    } else if (state3 != disabled && CheckPlayerStaminaWarning20(Field<void*>(self, 0x135C))) {
        Field<ActionParams>(self, 0x1498) = actionParams[3];
        Field<u8>(Field<void*>(self, 0x135C), 0x158) = 1;
        ChangePlayerState(self, state3);
    } else if (state4 != disabled && CheckPlayerStaminaWarning40(Field<void*>(self, 0x135C))) {
        Field<ActionParams>(self, 0x1498) = actionParams[4];
        Field<u8>(Field<void*>(self, 0x135C), 0x159) = 1;
        ChangePlayerState(self, state4);
    } else if (state5 != disabled && CheckPlayerCriticalHungerWarning(Field<void*>(self, 0x135C))) {
        Field<ActionParams>(self, 0x1498) = actionParams[5];
        ApplyHungerMoodPenalty(Field<void*>(self, 0x135C));
        Field<u8>(Field<void*>(self, 0x135C), 0x15A) = 1;
        ChangePlayerState(self, state5);
    } else if (state6 != disabled && CheckPlayerHungerWarning(Field<void*>(self, 0x135C))) {
        Field<ActionParams>(self, 0x1498) = actionParams[6];
        Field<u8>(Field<void*>(self, 0x135C), 0x15B) = 1;
        ChangePlayerState(self, state6);
    } else {
        changed = 0;
    }
    return changed;
}

void SetChildInterestFlags(void*, u32);

void SetChildInfluenceFromResident(void*, s32 action) {
    u32 flags;
    switch (action) {
    case 22:
        flags = 1;
        goto apply;
    case 20:
        flags = 4;
        goto apply;
    case 12:
    case 14:
        flags = 8;
        goto apply;
    case 21:
        flags = 0x20;
    apply:
        SetChildInterestFlags(roomActors, flags);
        break;
    }
}

void SetChildInfluenceFromItem(void*, s32 item) {
    const ItemInfo& info = itemTable[item];
    u32 flags = 0;
    if (item == 5) {
        flags = 0xE;
    } else if (int(item) == 0x4FC || int(item) == 0x4FD) {
        flags = 6;
    } else {
        switch (info.category) {
        case 1:
        case 2:
        case 3:
        case Seed:
        case 16:
            flags = 0x10;
            break;
        case 5:
            flags = 6;
            break;
        case 6:
        case 7:
            flags = 2;
            break;
        }
    }
    SetChildInterestFlags(roomActors, flags);
}

void SetChildInfluenceFromTargetKind(void*, s32 action) {
    u32 flags = 0;
    switch (action) {
    case 20:
    case 21:
        flags = 0x10;
        break;
    case 27:
        flags = 2;
        break;
    }
    SetChildInterestFlags(roomActors, flags);
}

void SetChildInfluenceFromHeldItem(void* self, s32 item) {
    if (item == NoItem) {
        SetChildInterestFlags(roomActors, 2);
    } else {
        SetChildInfluenceFromItem(self, item);
    }
}

void SetChildInfluenceFromTargetIdAndItem(void*, s32 action, s32 item) {
    u32 flags = 0;
    switch (action) {
    case 0x28:
    case 0x29:
    case 0x2A:
    case 0x2B:
    case 0x2C:
    case 0x2D:
    case 0x2E:
    case 0x2F:
        if (int(item) == 3 || int(item) == 4) {
            flags = 2;
        }
        break;
    case 0x30:
    case 0x31:
    case 0x32:
    case 0x33:
    case 0x34:
    case 0x35:
    case 0x36:
    case 0x37:
        if (item == 2) {
            flags = 2;
        }
        break;
    }
    SetChildInterestFlags(roomActors, flags);
}

void SetChildInfluenceFromTargetKindAndItem(void*, s32 action, s32 item) {
    u32 flags = 0;
    if ((action == 0x1B && item == 3) || (action == 0x29 && item == 3) ||
        (action == 0x30 && (item == 3 || item == 6))) {
        flags = 2;
    }
    SetChildInterestFlags(roomActors, flags);
}
}
