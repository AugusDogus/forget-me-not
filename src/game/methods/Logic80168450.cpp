#include "game/ActorSpeed.h"
#ifdef AWL_HOST
#include "game/FieldEvent.h"
#include "game/MotionActor.h"
#include "game/ResidentSlots.h"
#include "game/SaveGame.h"
#include "sdk/pets.h"
#endif
#include "game/Field.h"
#include "game/Random.h"
#include "game/Directions.h"

#ifdef AWL_HOST
typedef FieldEvent MotionEvent;
#else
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

#endif

extern "C" {
#ifndef AWL_HOST
extern MotionData* gSaveGame;
extern void* gRuntimeState;
#endif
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
#ifdef AWL_HOST
    f32 height = offset + GetCharacterModelHeight(self->id);
    CreateObjectIconForRoom(gIconManager, type, gSaveGame->rooms[self->id], &gSaveGame->positions[self->id],
                            1, height, 1.0f);
    u8& value = self->level;
#else
    MotionData* data = gSaveGame;
    f32 height = offset + GetCharacterModelHeight(self->id);
    CreateObjectIconForRoom(gIconManager, type, data->maps[self->id], &data->positions[self->id], 1, height,
                1.0f);
    u8& value = Field<u8>(self, 0x15C);
#endif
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
    self->pose.arrived = true;
    self->SetMode(3);
    u32 minimum = lbl_80348908;
    self->timer = minimum + NextRandom() % (lbl_8034890C - minimum + 1);
    PlayDogMotionSound(self);
    self->Play(13, ActorSpeed(self->id).Get());
    --self->timer;
}

s32 ContinueDogSoundSequence(SimpleMotion* self) {
#ifdef AWL_HOST
    if (!IsCurrentMotionFinished(&self->model->playback))
#else
    if (!IsCurrentMotionFinished(static_cast<u8*>(self->model) + 0x54))
#endif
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
#ifdef AWL_HOST
    AwlSetCarriedPetModel(self->model->resources.model);
    self->cosine = cos(3.141592653589793f);
    self->variant = false;
    self->collider.enabled = false;
    self->model->locked = true;
#else
    Field<s32>(gRuntimeState, 0x3EC) = Field<s32>(self->model, 0x14);
    Field<f32>(self, 0x68) = cos(3.141592653589793f);
    Field<bool>(self, 0x17C) = false;
    self->fieldD8 = false;
    Field<bool>(self->model, 0x15C) = true;
#endif
}

void StartDogPickupMotion(SimpleMotion* self) {
    self->Play(11, ActorSpeed(self->id).Get());
    self->pose.arrived = true;
#ifdef AWL_HOST
    self->pose.SetPosition(gSaveGame->positions[0]);
#else
    SetVec(Field<Vec>(self, 0x100), gSaveGame->positions[0]);
#endif
}

s32 FinishDogReactionAndNotify(SimpleMotion* self) {
#ifdef AWL_HOST
    if (!IsCurrentMotionFinished(&self->model->playback))
#else
    if (!IsCurrentMotionFinished(static_cast<u8*>(self->model) + 0x54))
#endif
        return 0;
#ifdef AWL_HOST
    BeginTimedDogMotion(self, self->previous, 10, 10);
    FieldEvent event(self->sender, 28, self->ActorId::id);
#else
    BeginTimedDogMotion(self, Field<s32>(self, 0x158), 10, 10);
    MotionEvent event(Field<s32>(self, 0x18C), Field<s32>(Field<void*>(self, 0x14), 4));
#endif
    SendActorMessage(&event);
    return 0;
}
}
