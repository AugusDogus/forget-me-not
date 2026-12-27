#include "game/Field.h"
#include "game/MapWorld.h"
#include "game/Memory.h"
#include "game/VectorMath.h"
#include "wlp0/states/ObjectSyoMini.h"

extern "C" {
double atan2(double y, double x);
double cos(double);
double sin(double);
extern const Vec tombPlayerPath[9];
extern const void* tombMotionSequences[4];
void UpdateMotionSequence(void*);
void AdvanceCharacterFaceAnimation(void*);
void SetMotionSequenceSpeed(void*, f32);
bool IsCurrentMotionFinished(void*);
void ChangeMotionSequence(void*, const void*);
void SetCharacterFaceExpression(void*, s32);
void SetActorPosition(void*, const Vec*);
void ResolveFieldMovement(MapWorld*, Vec*, const Vec*, const Vec*);
}

struct MiniPlayer : ObjectSyoMini {
    s32 action;
    s32 previous;
    u8 model[0x10C - 0xC8];
    u8 motion[0x1DC - 0x10C];
    u8 expression[0x22C - 0x1DC];
    f32 angle;
    Vec position;
    Vec direction;
    f32 length;
    f32* distances;
    f32* headings;
    u32 step;
    u32 segment;
    u32 steps;

    void EnterMove() {
        state = 3;
        (this->*objectSyoMiniTable0[state].enter)();
    }

    void SetPosition(const Vec& point) {
        SetActorPosition(data + 0x30, &point);
    }

    void SetDirection() {
        CopyVector(&Field<Vec>(this, 0x58), &direction);
    }

    void PlaceOnPath() {
        f32 span;
        f32 distance = length * step / steps;
        if (distance > distances[segment]) {
            ++segment;
        }
        f32 heading = headings[segment];
        if (segment == 0) {
            span = distances[0];
        } else {
            distance -= distances[segment - 1];
            span = distances[segment] - distances[segment - 1];
        }
        position.x =
            tombPlayerPath[segment].x +
            distance * (tombPlayerPath[segment + 1].x - tombPlayerPath[segment].x) / span;
        position.y = 0.0f;
        position.z =
            tombPlayerPath[segment].z +
            distance * (tombPlayerPath[segment + 1].z - tombPlayerPath[segment].z) / span;
        direction.x = (f32)cos(heading);
        direction.y = 0.0f;
        direction.z = (f32)sin(heading);
        SetPosition(position);
        SetDirection();
        ResolveFieldMovement(gMapWorld, &position, &position, &position);
        SetPosition(position);
        SetDirection();
    }

    Vec OffsetPoint(f32 amount) {
        Vec facing = Field<Vec>(this, 0x58);
        Vec point = Field<Vec>(this, 0x4C);
        f32 norm = SquareRoot(facing.x * facing.x + facing.z * facing.z);
        point.x -= amount * facing.x / norm;
        point.z -= amount * facing.z / norm;
        return point;
    }
};

extern "C" {
void BuildTombPlayerPath(MiniPlayer* self) {
    f32 total = 0.0f;
    self->distances = new ("ObjectSyoMini.cpp", 281) f32[8];
    self->headings = new ("ObjectSyoMini.cpp", 282) f32[8];
    for (int i = 0; i < 8; ++i) {
        f32 dx = tombPlayerPath[i + 1].x - tombPlayerPath[i].x;
        f32 dz = tombPlayerPath[i + 1].z - tombPlayerPath[i].z;
        total += SquareRoot(dx * dx + dz * dz);
        self->headings[i] = 1.5707964f + (f32)atan2(dz, dx);
        self->distances[i] = total;
    }
    self->length = total;
}

s32 UpdateTombPlayerResume(MiniPlayer* self, StateEvent*) {
    UpdateMotionSequence(self->motion);
    AdvanceCharacterFaceAnimation(self->expression);
    SetMotionSequenceSpeed(self->motion, 2.0f);
    switch (self->action) {
    case 3:
        self->EnterMove();
        break;
    case 2:
    case 4:
    case 5:
        if (IsCurrentMotionFinished(self->motion)) {
            self->EnterMove();
        }
        break;
    }
    return 0;
}

void EnterTombPlayerReady(MiniPlayer* self) {
    self->previous = self->state;
    ChangeMotionSequence(self->motion, tombMotionSequences[0]);
    SetCharacterFaceExpression(self->expression, 0);
    self->PlaceOnPath();
}

void BeginTombPlayerStep(MiniPlayer* self) {
    self->previous = self->state;
    ChangeMotionSequence(self->motion, tombMotionSequences[1]);
    SetMotionSequenceSpeed(self->motion, 2.0f);
    self->PlaceOnPath();
    self->angle += 0.10471976f;
    ++self->step;
}

s32 UpdateTombPlayerStep(MiniPlayer* self, StateEvent*) {
    SetMotionSequenceSpeed(self->motion, 2.0f);
    UpdateMotionSequence(self->motion);
    AdvanceCharacterFaceAnimation(self->expression);
    if (IsCurrentMotionFinished(self->motion)) {
        self->EnterMove();
    }
    return 0;
}

void BeginTombPlayerStepBack(MiniPlayer* self) {
    self->previous = self->state;
    ChangeMotionSequence(self->motion, tombMotionSequences[2]);
    Vec point = self->OffsetPoint(0.7f);
    ResolveFieldMovement(gMapWorld, &point, &point, &point);
    CopyVector(&self->position, &point);
    self->SetPosition(self->position);
    SetCharacterFaceExpression(self->expression, 14);
}

s32 UpdateTombPlayerStepBack(MiniPlayer* self, StateEvent*) {
    UpdateMotionSequence(self->motion);
    AdvanceCharacterFaceAnimation(self->expression);
    if (IsCurrentMotionFinished(self->motion)) {
        Vec point = self->OffsetPoint(-0.7f);
        ResolveFieldMovement(gMapWorld, &point, &point, &point);
        self->SetPosition(point);
        self->EnterMove();
        SetCharacterFaceExpression(self->expression, 0);
    }
    return 0;
}
}
