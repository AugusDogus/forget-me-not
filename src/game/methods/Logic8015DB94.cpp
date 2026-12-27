#ifdef AWL_HOST
#include "game/ResidentSlot.h"
#include "sdk/pets.h"
#endif
#include "game/Field.h"
#include "game/MapObject.h"
#include "game/SavedPositions.h"
#include "game/Virtual.h"
#include "game/states/VariantMotionStates.h"
#include "game/FrameEvents.h"

struct PetMotion {
    s32 room;
    Vec position;
    Vec heading;
    u8 field1C[0x44 - 0x1C];
    s32 angle;

    void SetPosition(Vec value) {
        position = value;
    }

    void SetHeading(Vec value) {
        heading = value;
    }
};

extern "C" {
void SetPetMotionState(VariantMotionStates*, s32, s32, s32);
#ifdef AWL_HOST
s32 CalculateActorPathHeading(PetPose*, Vec);
#else
s32 CalculateActorPathHeading(PetMotion*, Vec);
#endif
}

static inline s32 ModelId(VariantMotionStates* actor) {
#ifdef AWL_HOST
    return actor->model->id;
#else
    return Field<s32>(Field<void*>(actor, 0xC0), 4);
#endif
}

static inline s32 HandlePetEvent(VariantMotionStates* actor, s32 kind) {
    s32 id = ModelId(actor);
    switch (kind) {
    case 42:
#ifdef AWL_HOST
        if (AwlActivePet() == actor)
            AwlActivePet() = NULL;
        delete static_cast<PetController*>(actor);
#else
        delete reinterpret_cast<Polymorphic<0x10>*>(actor);
#endif
        return 0;
    case 41:
        if (id == -1) {
            return 0;
        }
        return 3;
    case 40:
        return 0;
    case 38:
        return 0;
    default:
        return 3;
    }
}

extern "C" s32 HandleCatActorEvent(VariantMotionStates* actor, StateEvent* event) {
    s32 kind = event->kind;
    if (kind == 50) {
        SetPetMotionState(actor, 1, 1, 2);
        return 0;
    }
    s32 result = HandlePetEvent(actor, kind);
    if (result == 3) {
        if (event->kind == ActorRoomChange::Kind) {
            const ActorRoomChange* placement = Field<const ActorRoomChange*>(event, 8);
#ifndef AWL_HOST
            SavedPositions* save = gSaveGame;
#endif
            s32 room = placement->room;
            Vec position;
            Vec heading;
            position = placement->position;
            heading = placement->heading;
#ifdef AWL_HOST
            SetActorLocation(actor, room, &position);
            actor->object.Move(&position, &position, &position);
            SetActorLocation(actor, room, &position);
            actor->direction = heading;
            actor->status.room = room;
            actor->status.SetPosition(position);
            actor->status.direction = heading;
            actor->status.angle = CalculateActorPathHeading(&actor->status, heading);
            AwlSetPetLocation(ModelId(actor), room, position, heading);
#else
            SetActorLocation(&Field<ItemGroup59>(actor->data + 0x30, 0), room, &position);
            Field<MapObjectBase>(actor, 0xC4).Move(&position, &position, &position);
            SetActorLocation(&Field<ItemGroup59>(actor->data + 0x30, 0), room, &position);
            Field<Vec>(actor, 0x58) = heading;
            save->SetPosition(ModelId(actor), room, position);
            save->SetHeading(ModelId(actor), heading);
            PetMotion& motion = Field<PetMotion>(actor, 0x188);
            motion.room = room;
            motion.SetPosition(position);
            motion.SetHeading(heading);
            Field<s32>(actor, 0x1CC) = CalculateActorPathHeading(&motion, heading);
#endif
            return 0;
        }
        return (actor->*variantMotionStatesTable[actor->state].handlers[3])(event);
    }
    return result;
}

#ifdef AWL_HOST
typedef PetController PetTimers;
#else
struct PetTimers {
    u8 data[0x1E0];
    s32 state;
    s32 field1E4;
    s32 field1E8;
    u32 timer;
    u32 interval;
    u32 elapsed;
    u32 limit;
    u8 variant;
    bool expired;
};
#endif

extern "C" {
extern void* gRuntimeState;
GameTime GetCatLastUpdateTime(const void*);
u8 IsGameTimeUnset(const GameTime*);

void AdvanceCatTimers(PetTimers* pet) {
#ifdef AWL_HOST
    GameTime previous = AwlPetLastUpdate();
#else
    GameTime previous = GetCatLastUpdateTime(gRuntimeState);
#endif
    GameTime current = *gClock;
    if (IsGameTimeUnset(&previous) == 1) {
        return;
    }
    if (IsGameTimeUnset(&current) == 1) {
        return;
    }
    u32 ticks = current.ticks - previous.ticks;
    while (ticks >= 36000) {
        if (pet->limit > pet->elapsed) {
            ++pet->elapsed;
        } else if (pet->expired == true) {
            pet->expired = false;
        }
        ticks -= 36000;
    }
    while (ticks >= 600) {
        if (pet->state == 18) {
            if (pet->timer < pet->interval) {
                ++pet->timer;
            }
        } else if (pet->state != 28 && pet->timer != 0) {
            --pet->timer;
        }
        ticks -= 600;
    }
}
}

extern "C" bool CanHideCat(const void* self) {
    bool valid = true;
    for (s32 i = 0; i < 2; ++i) {
#ifdef AWL_HOST
        const PetController* pet = static_cast<const PetController*>(self);
        s32 state = i == 0 ? pet->state : pet->field64;
#else
        s32 state = i == 0 ? Field<s32>(self, 0x1E0) : Field<s32>(self, 0x1E4);
#endif
        if (static_cast<u32>(state) - 18 <= 14 || state == 33)
            valid = false;
    }
    return valid;
}
