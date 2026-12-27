#include "game/Field.h"
#include "game/FishingMotion.h"
#include "game/State.h"

#ifdef AWL_HOST
#include "game/FrameArchive.h"
#include "game/FishingTask.h"
#include "game/FieldEvent.h"
#else
struct FrameArchive;
struct FrameGroup;

struct IndexKey {
    s32 index;
    f32 time;
};

struct FrameTrack {
    u32 count;
    f32 duration;
    IndexKey keys[1];
};

struct IndexTrack;
#endif

extern "C" {
u32 GetFrameClockMilliseconds();
void FindIndexTrackKeys(IndexTrack*, IndexKey**, IndexKey**, f32);
FrameGroup* GetFrameGroup(FrameArchive*, u32);
FrameTrack* GetFrameTrack(FrameGroup*, u32);

void BeginBobberNibble(FishingTask* self) {
    self->phase = 0;
    self->mode = 1;
    PlayFishSplashSound();
}

s32 HandleFishingBobberCommand(FishingTask* self, StateEvent* event) {
    if (event->kind != 0x31) {
        return 3;
    } else {
#ifdef AWL_HOST
        ChangeFishingBobberState(self, static_cast<FieldStateEvent*>(event)->data);
#else
        ChangeFishingBobberState(self, Field<s32>(event, 8));
#endif
        return 3;
    }
}

MotionSequence* ResetMotionSequence(MotionSequence* self) {
    self->current = NULL;
    self->first = NULL;
#ifdef AWL_HOST
    self->child = NULL;
    self->storage = NULL;
    self->object = NULL;
    self->attachment = NULL;
#else
    Field<ActorModel*>(self, 0xC0) = NULL;
    Field<void*>(self, 0xCC) = NULL;
    Field<GplInstance*>(self, 0xC4) = NULL;
    Field<ActorModel*>(self, 0xC8) = NULL;
#endif
    self->speed = 1.0f;
    self->defaultTime = 1000;
    self->defaultRepeats = 1;
    self->until = 0;
    self->cycles = 0;
    self->cycle = 0;
#ifdef AWL_HOST
    self->model = NULL;
    self->banks = NULL;
    self->expression = NULL;
    self->effect = NULL;
#else
    Field<ActorModel*>(self, 0x30) = NULL;
    Field<MotionBank*>(self, 0x34) = NULL;
    Field<void*>(self, 0x38) = NULL;
    Field<void*>(self, 0x3C) = NULL;
#endif
    return self;
}

bool SelectMotionSequence(MotionSequence* self, const MotionStep* sequence) {
    if (self->first == sequence) {
        return false;
    }
    self->SetSequence(sequence);
    return true;
}

bool IsMotionStepHeld(const MotionSequence* self) {
    return self->current->PlayMode() == MotionStep::Hold;
}

void RestartMotionSequence(MotionSequence* self) {
    self->current = self->first;
    StartMotionStep(self);
}
}

inline void MotionSequence::SetChild(GplInstance* childObject, ActorModel* childAttachment) {
    object = childObject;
    attachment = childAttachment;
    UpdateMotionAttachments(this);
}

extern "C" {
void SetMotionChildObject(MotionSequence* self, GplInstance* object) {
    self->SetChild(object, NULL);
}

void SetMotionChildAttachment(MotionSequence* self, ActorModel* attachment) {
    self->SetChild(NULL, attachment);
}

void ClearMotionChildAttachment(MotionSequence* self) {
    self->SetChild(NULL, NULL);
}

IndexTrack* SetIndexTrackTime(IndexTrack* self, f32 time) {
    if (time < 0.0f) {
        time = 0.0f;
    } else {
        f32 duration = Field<FrameTrack*>(self, 0)->duration;
        if (time > duration) {
            time = duration;
        }
    }
#ifdef AWL_HOST
    self->time = time;
#else
    Field<f32>(self, 8) = time;
#endif
    return self;
}

s32 SampleIndexTrack(IndexTrack* self) {
    IndexKey* left;
    IndexKey* right;
#ifdef AWL_HOST
    FindIndexTrackKeys(self, &left, &right, self->time);
#else
    FindIndexTrackKeys(self, &left, &right, Field<f32>(self, 8));
#endif
    return left->index;
}

u32 StartIndexTrack(IndexTrack* self, FrameArchive* archive, u32 group, u32 track) {
#ifdef AWL_HOST
    return self->Start(GetFrameTrack(GetFrameGroup(archive, group), track));
#else
    Field<FrameTrack*>(self, 0) = GetFrameTrack(GetFrameGroup(archive, group), track);
    Field<f32>(self, 8) = 0.0f;
    u32 start = GetFrameClockMilliseconds();
    Field<u32>(self, 4) = start;
    Field<f32>(self, 0xC) = 1.0f;
    return start;
#endif
}
}
