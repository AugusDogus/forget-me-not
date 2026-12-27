#include "game/ActorModel.h"
#include "game/Directions.h"
#include "game/Random.h"
#include "game/Task.h"
#include "game/VectorMath.h"
#ifdef AWL_HOST
#include "game/EventInterpreter.h"
#include "wlp2/HybridPlant.h"
#endif

namespace Hybrid {
#ifndef AWL_HOST
struct Interaction {
    virtual ~Interaction() {}

    virtual s32 Interact(u32 events);
};

struct InteractionIds : Interaction {
    InteractionIds() {
        ids[0] = -1;
        ids[1] = -1;
        ids[2] = -1;
    }

    virtual ~InteractionIds() {}

    virtual void GetIds(s32* out);
    s32 ids[3];
};

template <int Index> struct Link : ListNode<Link<Index> >, virtual InteractionIds {
    virtual ~Link();
};

template <> struct Link<2> : ListNode<Link<2> >, virtual InteractionIds {
    virtual ~Link();
    void SetRoom(s32 room, const Vec* position);
    s32 flags;
    Vec position;
    Vec heading;
    s32 kind;
    f32 facing;
    f32 radiusSquared;
};

struct MapObject : Link<0>, Link<1>, Link<2> {
    MapObject(s32 first, s32 second, s32 third);
    virtual ~MapObject();
};
struct Character {
    u8 data[0x10];
    s32 renderState;
    ActorModel* model;
    u8 data18[8];
    TexturePalette* palette;
    TexturePalette* overlay;
    u8 data28[0xFC];
    u8 face[1];
};
#endif

extern "C" {
#ifndef AWL_HOST
extern u8* gEventManager;
#endif
double atan2(double y, double x);
void ApplyCharacterFaceTextures(void*, ActorModel*, TexturePalette*, TexturePalette*, TexturePalette*);
bool IsActorControlledByEvent(void* flags, s32 id);
void RegisterActorShadowDraw(void* state);
}

#ifndef AWL_HOST
struct Motion {
    Vec offset;
    Vec step;
    s32 duration;
    s32 remaining;
    s16 mode;
    s16 cycles;
    bool returning;

    Motion() {
        Reset();
    }

    void Reset() {
        Vec zero = {0.0f, 0.0f, 0.0f};
        CopyVector(&step, &zero);
        CopyVector(&offset, &step);
        duration = remaining = 0;
        mode = cycles = 0;
        returning = false;
    }
};

struct Turn {
    Vec target;
    f32 angle;
    bool done;

    Turn() {
        Reset();
    }

    void Reset() {
        Vec zero = {0.0f, 0.0f, 0.0f};
        CopyVector(&target, &zero);
        angle = 0.0f;
        done = false;
    }
};

struct Choice {
    s32 phase;
    s32 entry;
    s32 message;
    s16 count;
    s16 score;
    s16 total;
    bool seen;
    bool ended;

    Choice() {
        entry = 0x31;
        message = 0x5E;
        phase = 12;
        count = 0;
        score = 0;
        total = 0;
        seen = false;
        ended = false;
    }
};

struct Message {
    Message();
    virtual ~Message();
    void Clear();
    u32 length;
    u8* data;
};

struct Result {
    Message text;
    s32 first;
    s32 second;
    s32 item;
    s32 type;
    s32 field1C;
    s16 field20;
    bool field22;
    bool discovered;

    Result() {
        text.Clear();
        first = second = item = 0;
        type = 6;
        field20 = 0;
        field22 = false;
        discovered = false;
    }
};

struct Plant : MapObject, Task {
    Plant();
    virtual ~Plant();
    s32 EndUpdate(u32 events);
    s32 BeginUpdate(u32 events);
    s32 Tick(u32 events);
    s32 LateUpdate(u32 events);
    s32 Draw(u32 events);
    s32 Interact(u32 events);
    void GetIds(s32* out);

    Character* character;
    s32 fieldC0;
    Vec location;
    Vec direction;
    s32 state;
    s32 fieldE0;
    s32 fieldE4;
    Motion motion;
    Turn turn;
    Choice choice;
    Result result;
};
#endif

s32 Plant::LateUpdate(u32) {
#ifdef AWL_HOST
    if (IsActorControlledByEvent(&gEventManager->script, 38)) {
#else
    if (IsActorControlledByEvent(gEventManager + 0x60, 38)) {
#endif
        return 0;
    }

    Mtx correction;
    Mtx rotation;
    Vec angles = origin;
    f32 yaw = atan2(direction.x, direction.z);
    angles.x += 0.017453292f * motion.offset.x;
    angles.y += 0.017453292f * motion.offset.y;
    angles.z += 0.017453292f * motion.offset.z + yaw;

    PSMTXIdentity(correction);
    PSMTXIdentity(rotation);
    PSMTXRotRad(rotation, 'z', angles.z);
    PSMTXConcat(correction, rotation, correction);
    PSMTXRotRad(rotation, 'y', angles.y);
    PSMTXConcat(correction, rotation, correction);
    PSMTXRotRad(rotation, 'x', angles.x);
    PSMTXConcat(correction, rotation, correction);

#ifdef AWL_HOST
    ResidentResources& resources = character->resources;
    resources.model->SetCorrection(correction, 2);
    resources.model->Pose()->SetEuler(0.0f, 0.0f, 0.0f);
    resources.model->Pose()->SetTranslation(location.x, location.y, location.z);
    resources.model->Update();
    ApplyCharacterFaceTextures(&character->face, resources.model, resources.eyes, resources.mouth, NULL);
    RegisterActorShadowDraw(&resources);
#else
    character->model->SetCorrection(correction, 2);
    character->model->Pose()->SetEuler(0.0f, 0.0f, 0.0f);
    character->model->Pose()->SetTranslation(location.x, location.y, location.z);
    character->model->Update();
    Character* actor = character;
    ApplyCharacterFaceTextures(actor->face, actor->model, actor->palette, actor->overlay, NULL);
    RegisterActorShadowDraw(&character->renderState);
#endif
    gTasks->DrawQueue::Register(this, 0x2001);
    return 0;
}

extern "C" bool StartHybridPlantTurn(Plant* self, Turn* turn, const Vec* target) {
    Vec delta;
    Vec direction;
    PSVECSubtract(target, &self->location, &delta);
    PSVECNormalize(&delta, &direction);
    f32 angle = -(57.29578f * f32(atan2(direction.x, direction.z)));
    // Both bounds use positive five degrees in the original comparison.
    if (angle <= 5.0f && angle >= 5.0f) {
        CopyVector(&turn->target, target);
        turn->angle = 0.0f;
        turn->done = true;
        return false;
    }
    CopyVector(&turn->target, target);
    turn->angle = angle;
    turn->done = false;
    return true;
}

extern "C" bool UpdateHybridPlantTurn(Plant* self, Turn* turn) {
    if (turn->done) {
        return true;
    }
    f32 angle = 57.29578f * f32(atan2(self->direction.x, self->direction.z));
    if (5.0f + turn->angle >= angle && angle >= turn->angle - 5.0f) {
        turn->done = true;
    }
    Mtx rotation;
    PSMTXRotRad(rotation, 'y', angle > turn->angle ? -0.08726646f : 0.08726646f);
    PSMTXMultVec(rotation, &self->direction, &self->direction);
    return false;
}

extern "C" {
extern s32 lbl_3_data_4238;
extern s32 lbl_3_data_423C;
extern s32 lbl_3_data_4240;
extern s32 lbl_3_data_4244;
extern s32 lbl_3_data_4248;
extern s32 lbl_3_data_424C;
extern s32 lbl_3_data_4250;
extern s32 lbl_3_data_4254;
extern s32 lbl_3_data_4258;
extern s32 lbl_3_data_425C;
extern s32 lbl_3_data_4260;
extern s32 lbl_3_data_4264;
extern s32 lbl_3_data_4268;
extern s32 lbl_3_data_426C;
extern s32 lbl_3_data_4270;
extern s32 lbl_3_data_4274;
extern s32 lbl_3_data_4278;
extern s32 lbl_3_data_427C;
}

static inline s32 Roll(s32 low, const s32& high) {
    return low + NextRandom() % (high - low + 1);
}

extern "C" void StartRandomHybridPlantMotion(Plant*, Motion* motion) {
    motion->Reset();
    if (Roll(lbl_3_data_4238, lbl_3_data_423C) >= 80) {
        motion->duration = 75;
        motion->cycles = 2;
        if (Roll(lbl_3_data_4240, lbl_3_data_4244) >= 50) {
            motion->mode = 16;
        } else {
            motion->mode = 23;
        }
        s32 axis = Roll(lbl_3_data_4248, lbl_3_data_424C);
        if (axis < 30) {
            motion->step.y = f32(Roll(lbl_3_data_4250, lbl_3_data_4254)) / motion->duration;
        } else if (axis < 60) {
            motion->step.x = f32(Roll(lbl_3_data_4258, lbl_3_data_425C)) / motion->duration;
        } else {
            motion->step.z = f32(Roll(lbl_3_data_4260, lbl_3_data_4264)) / motion->duration;
        }
    } else {
        motion->duration = 75;
        motion->mode = 2;
        motion->cycles = 2;
        motion->step.y = f32(Roll(lbl_3_data_4268, lbl_3_data_426C)) / motion->duration;
        motion->step.z = f32(Roll(lbl_3_data_4270, lbl_3_data_4274)) / motion->duration;
        if (Roll(lbl_3_data_4278, lbl_3_data_427C) >= 50) {
            motion->step.z *= -1.0f;
        }
    }
    motion->remaining = motion->duration;
}
} // namespace Hybrid
