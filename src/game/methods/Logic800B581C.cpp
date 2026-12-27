#include "game/AnimalMovement.h"
#include "dolphin/mtx.h"
#include "game/ActorSpeed.h"
#include "game/CharacterProfile.h"
#include "game/Field.h"
#include "game/Random.h"

namespace {
struct Companion {
    s32 kind;
    u8 field04[0x20];
    AnimalMovement movement;
    s32 stat6C;
    u8 field70[0x2C];
    s32 stat9C;
    u8 fieldA0[0x88];
    s32 stat128;
};
} // namespace

extern "C" {
u8 IsBarnActorId(s32);
u8 IsCoopActorId(s32);
u8 IsStandardCharacterId(s32);
s32 FindNearbyHouseholdActor(void*, s32, const Vec*);
s32 ChooseNearbyAnimalTarget(void*, s32, const Vec*);
u8 ShouldSheepChaseTarget(void*);
ProfileRecord* FindAnimalRecord(void*, s32);
extern s32 lbl_80347250;
extern s32 lbl_80347254;
extern s32 lbl_80347258;
extern s32 lbl_8034725C;
extern s32 lbl_80347260;
extern u8* gSaveGame;

static inline bool Follow(Companion* self, s32 id, s32 room, const Vec* position) {
    AnimalMovement previous = self->movement;
    SetAnimalFollowTarget(&self->movement, 19, id, room, position);
    return TryAnimalMovementPlan(&self->movement, &previous);
}

bool TryStartGoatFollow(Companion* self, s32 room, const Vec* position) {
    s32 id = FindNearbyHouseholdActor(self, room, position);
    if (self->stat9C <= lbl_80347250 && id != -1) {
        if (id == 0 && room == 1) {
            s32 state = Field<s32>(gSaveGame, 0x11CC4);
            if (state == 3 || state == 4) {
                return Follow(self, id, room, position);
            }
            return false;
        }
        return false;
    }
    if (self->movement.mode == 19 &&
        (IsBarnActorId(self->movement.targetId) || IsCoopActorId(self->movement.targetId))) {
        return false;
    }
    s32 minimum = lbl_80347254;
    s32 roll = minimum + NextRandom() % (lbl_80347258 - minimum + 1);
    if (roll <= 2) {
        s32 target = ChooseNearbyAnimalTarget(self, room, position);
        if (target == -1) {
            return false;
        }
        return Follow(self, target, room, position);
    }
    return false;
}

static inline void Chase(Companion* self, bool* changed, s32 id, s32 room, const Vec* position) {
    AnimalMovement previous = self->movement;
    ChooseAnimalChaseTarget(&self->movement, id, room, position, self->stat128);
    self->movement.speed = 2.5f * ActorSpeed(self->kind, ActorSpeed::Group).Get() / 30.0f;
    *changed = TryAnimalMovementPlan(&self->movement, &previous);
}

bool TryStartSheepFollowOrChase(Companion* self, bool* changed, s32 room, const Vec* position) {
    *changed = false;
    s32 id = FindNearbyHouseholdActor(self, room, position);
    if (id == -1) {
        return false;
    }
    if (id == 0 && (self->stat6C >= lbl_8034725C || self->stat9C <= lbl_80347260)) {
        if (room == 1) {
            return Follow(self, id, room, position);
        }
        return false;
    }
    IsStandardCharacterId(id);
    if (IsBarnActorId(id) && FindAnimalRecord(gSaveGame + 0x27E60, id)->kind == 24) {
        return Follow(self, id, room, position);
    }
    if (ShouldSheepChaseTarget(self)) {
        Chase(self, changed, id, room, position);
    } else {
        *changed = false;
    }
    return false;
}
}
