#include "game/Field.h"
#include "game/VectorMath.h"
#include "wlp0/states/ObjectSyoDrink.h"

#ifdef AWL_HOST
#include "wlp0/MiniCostume.h"
extern "C" {
void ChangeMotionSequence(MiniMotion*, const MotionStep*);
void UpdateMotionSequence(MiniMotion*);
s32 SetActorPosition(ItemGroup59*, const Vec*);
}

typedef DrinkGuide DrinkGuideMove;
void DrinkGuide::Stand() {
    state = 0;
    (this->*objectSyoDrinkTable1[state].enter)();
}

void DrinkGuide::SetPosition(const Vec& point) { SetActorPosition(this, &point); }
#else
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
#endif

extern "C" {
void StartDrinkGuideWalk(DrinkGuideMove* self) {
#ifdef AWL_HOST
    Vec point = self->position;
    ChangeMotionSequence(&self->motion, drinkMotionSequences[3]);
#else
    Vec point = Field<Vec>(self, 0x4C);
    ChangeMotionSequence(self->motion, drinkMotionSequences[3]);
#endif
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
#ifdef AWL_HOST
        self->direction = delta;
#else
        CopyVector(&Field<Vec>(self, 0x58), &delta);
#endif
    }
}

s32 UpdateDrinkGuideWalk(DrinkGuideMove* self, StateEvent*) {
#ifdef AWL_HOST
    UpdateMotionSequence(&self->motion);
    Vec point = self->position;
    Vec direction = self->direction;
#else
    UpdateMotionSequence(self->motion);
    Vec point = Field<Vec>(self, 0x4C);
    Vec direction = Field<Vec>(self, 0x58);
#endif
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
