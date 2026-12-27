#include "game/ActorSpeed.h"
#include "game/Field.h"
#include "game/Random.h"
#include "game/Directions.h"

struct MotionEvent {
    s32 sender;
    s32 kind;
    s32 flags;
    s32 state;
    s32 item;
    s32 target;
    s32 index;
    s32 object;
    Vec position;
    f32 angle;

    MotionEvent(s32 id, s32 from)
        : sender(from), kind(28), flags(0), state(0), item(id), target(-1), index(-1), object(0),
          position(origin), angle(0.0f) {}

    virtual ~MotionEvent() {}
};

struct MotionData {
    u8 prefix[0x29C78];
    Vec positions[130];
    s32 maps[130];
};

static inline void SetVec(Vec& out, Vec point) {
    out.x = point.x;
    out.y = point.y;
    out.z = point.z;
}

extern "C" {
extern MotionData* gSaveGame;
extern void* gRuntimeState;
extern void* gIconManager;
extern u32 lbl_80348908;
extern u32 lbl_8034890C;
void PlayDogMotionSound(SimpleMotion*);
void SelectNextDogMotion(SimpleMotion*);
u8 IsCurrentMotionFinished(void*);
f32 GetCharacterModelHeight(s32);
void CreateObjectIconForRoom(void*, s32, s32, const Vec*, s32, f32, f32);
void BeginTimedDogMotion(SimpleMotion*, s32, u32, u32);
s32 SendActorMessage(MotionEvent*);
f64 cos(f64);

void ShowDogAffinityReaction(SimpleMotion* self, s32 type, f32 offset) {
    MotionData* data = gSaveGame;
    f32 height = offset + GetCharacterModelHeight(self->id);
    CreateObjectIconForRoom(gIconManager, type, data->maps[self->id], &data->positions[self->id], 1, height,
                1.0f);
    u8& value = Field<u8>(self, 0x15C);
    if (type == 3) {
        if (value)
            --value;
    } else if (type == 1) {
        if (value < 100)
            ++value;
    } else if (type == 0) {
        if (value < 99)
            value += 2;
    }
}

void BeginDogSoundSequence(SimpleMotion* self) {
    self->active = true;
    self->SetMode(3);
    u32 minimum = lbl_80348908;
    self->timer = minimum + NextRandom() % (lbl_8034890C - minimum + 1);
    PlayDogMotionSound(self);
    self->Play(13, ActorSpeed(self->id).Get());
    --self->timer;
}

s32 ContinueDogSoundSequence(SimpleMotion* self) {
    if (!IsCurrentMotionFinished(static_cast<u8*>(self->model) + 0x54))
        return 0;
    if (self->timer) {
        PlayDogMotionSound(self);
        self->Play(13, ActorSpeed(self->id).Get());
        --self->timer;
    } else {
        SelectNextDogMotion(self);
    }
    return 0;
}

void PrepareDogPickup(SimpleMotion* self) {
    Field<s32>(gRuntimeState, 0x3EC) = Field<s32>(self->model, 0x14);
    Field<f32>(self, 0x68) = cos(3.141592653589793f);
    Field<bool>(self, 0x17C) = false;
    self->fieldD8 = false;
    Field<bool>(self->model, 0x15C) = true;
}

void StartDogPickupMotion(SimpleMotion* self) {
    self->Play(11, ActorSpeed(self->id).Get());
    self->active = true;
    SetVec(Field<Vec>(self, 0x100), gSaveGame->positions[0]);
}

s32 FinishDogReactionAndNotify(SimpleMotion* self) {
    if (!IsCurrentMotionFinished(static_cast<u8*>(self->model) + 0x54))
        return 0;
    BeginTimedDogMotion(self, Field<s32>(self, 0x158), 10, 10);
    MotionEvent event(Field<s32>(self, 0x18C), Field<s32>(Field<void*>(self, 0x14), 4));
    SendActorMessage(&event);
    return 0;
}
}
