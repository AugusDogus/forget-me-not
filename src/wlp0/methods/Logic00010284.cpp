#include "game/Field.h"
#include "game/VectorMath.h"
#include "wlp0/states/ObjectSyoDrink.h"

extern "C" {
extern const void* drinkMotionSequences[4];
void ChangeMotionSequence(void*, const void*);
void UpdateMotionSequence(void*);
void SetActorPosition(void*, const Vec*);
}

struct DrinkGuideMove : ObjectSyoDrink {
    u8 costume[0x44];
    u8 motion[0x20C - 0x104];
    Vec target;
    f32 remaining;

    void Stand() {
        state = 0;
        (this->*objectSyoDrinkTable1[state].enter)();
    }

    void SetPosition(const Vec& point) {
        SetActorPosition(data + 0x30, &point);
    }
};

extern "C" {
void StartDrinkGuideWalk(DrinkGuideMove* self) {
    Vec point = Field<Vec>(self, 0x4C);
    ChangeMotionSequence(self->motion, drinkMotionSequences[3]);
    Vec delta;
    delta.x = self->target.x - point.x;
    delta.y = self->target.y - point.y;
    delta.z = self->target.z - point.z;
    self->remaining = SquareRoot(delta.x * delta.x + delta.y * delta.y + delta.z * delta.z);
    if (self->remaining < 0.05f) {
        self->Stand();
        CopyVector(&point, &self->target);
        self->SetPosition(point);
        self->remaining = 0.0f;
    } else {
        delta.x /= self->remaining;
        delta.y /= self->remaining;
        delta.z /= self->remaining;
        CopyVector(&Field<Vec>(self, 0x58), &delta);
    }
}

s32 UpdateDrinkGuideWalk(DrinkGuideMove* self, StateEvent*) {
    UpdateMotionSequence(self->motion);
    Vec point = Field<Vec>(self, 0x4C);
    Vec direction = Field<Vec>(self, 0x58);
    if (self->remaining > 0.05f) {
        point.x += 0.05f * direction.x;
        point.y += 0.05f * direction.y;
        point.z += 0.05f * direction.z;
        self->remaining -= 0.05f;
    } else {
        CopyVector(&point, &self->target);
        self->remaining = 0.0f;
        self->Stand();
    }
    self->SetPosition(point);
    return 0;
}
}
