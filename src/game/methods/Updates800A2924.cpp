#include "game/AnimalMovement.h"
#include "game/FieldActor.h"
#include "game/MapObject.h"
#include "game/State.h"
#include "game/VectorMath.h"

#ifdef AWL_HOST
#include "game/RideAnimal.h"
#else
struct AnimalActor : PositionedActor, ListNode<AnimalActor> {
    u8 removed, hidden, disabled;
};

struct AnimalData {
    u32 kind, field04, index;
    u8 field0C[0x14];
    virtual bool Sick() const;
    AnimalMovement movement;
};

struct AnimalTransform {
    u32 flags;
    f32 offset, scale;
    Vec* position;
    Vec* direction;
    u32 field14;
};

struct AnimalModel;
struct RideAnimal : AnimalActor, TaskLinks {
    AnimalData* data;
    s32 state;
    AnimalModel* model;
    AnimalTransform transform;
    f32 slope;
    LinkedMapObject linked;
};

#endif

extern "C" {
s32 SetActorPosition(ItemGroup59&, const Vec*);
extern s32 lbl_80250078[4];

s32 GetPlotTint(s32 index) {
    return lbl_80250078[index];
}

static inline void ApplyHorseMovement(RideAnimal* self) {
    SetActorPosition(*self, &self->data->movement.position);
    CopyVector(&self->direction, &self->data->movement.direction);
}

void MoveHorseToDoor(RideAnimal* self, StateEvent*) {
    AdvanceAnimalMovement(&self->data->movement, false);
    ApplyHorseMovement(self);
}

void UpdateHorseDoorCrossing(RideAnimal* self, StateEvent*) {
    SetAnimalMovementObject(&self->data->movement, NULL);
    AdvanceAnimalMovement(&self->data->movement, false);
    SetAnimalMovementObject(&self->data->movement, &self->linked);
    ApplyHorseMovement(self);
}
}
