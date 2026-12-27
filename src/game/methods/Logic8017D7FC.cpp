#include "game/ActorModel.h"
#include "game/FishingMotion.h"
#include "game/Frame.h"
#include "game/ResourceArchive.h"

inline u32 MotionStep::Bank() const {
    return motion >> 25;
}

inline u32 MotionStep::Clip() const {
    return motion & 0x3FF;
}

inline bool MotionStep::End() const {
    return Clip() == 0x3FF;
}

inline u32 MotionStep::Amount() const {
    return (motion >> 14) & 0x3FF;
}

inline u32 MotionStep::Blend() const {
    u32 value = (options >> 6) & 0x1F;
    return value == 0x1F ? 10 : value;
}

inline s32 MotionStep::Child() const {
    u32 value = (options >> 11) & 0x7F;
    return value == 0x7F ? -1 : (s32)value;
}

inline s32 MotionStep::Expression() const {
    u32 value = options & 0x3F;
    return value == 0x3F ? -1 : (s32)value;
}

inline s32 MotionStep::Effect() const {
    u32 value = (options >> 19) & 0xFF;
    return value == 0xFF ? -1 : (s32)value;
}

struct MotionBank {
    AnimationBank* main;
    ResourceArchive skeletons;
    AnimationBank* child;
};

extern "C" {
void SetMotionFaceAnimation(void*, s32);
#ifdef AWL_HOST
struct EventTrack;
void* SetAnimationEventTrack(void*, EventTrack*);
EventTrack* GetAnimationEventTrack(s32);
#else
#ifdef AWL_HOST
struct EventTrack;
void* SetAnimationEventTrack(void*, EventTrack*);
EventTrack* GetAnimationEventTrack(s32);
#else
void SetAnimationEventTrack(void*, u32);
u32 GetAnimationEventTrack(s32);
#endif
#endif
// These call sites pass an extra selector and use the section index as a u16.
u16 FindFirstActorModelSection(ActorModel*, u32);
void SetActorModelFirstObject(ActorModel*, GplInstance*, u32);
void StartMotionBlend(MotionBlend*, ActorModel*, AnimationBank*, u32, u16, f32, u32);
bool UpdateMotionBlend(MotionBlend*, ActorModel*);
void ApplyMotionBlend(MotionBlend*, ActorModel*);
void SetMotionBlendRate(MotionBlend*, f32);
void SetMotionBlendLoop(MotionBlend*, bool);
void RewindMotionBlend(MotionBlend*);

void UpdateMotionSequence(MotionSequence* self) {
    s32 done = UpdateMotionBlend(&self->primary, self->model);
    s32 child = self->current->Child();
    if (child >= 0) {
        UpdateMotionBlend(&self->secondary, self->child);
    }
    if (self->current->PlayMode() == MotionStep::Hold) {
        if (done) {
            self->finished = true;
        }
        goto checkCycle;
    }
    if (self->finished) {
        if (!done || self->current->End()) {
            goto checkCycle;
        }
    } else if (self->current->PlayMode() == MotionStep::Timed) {
        if (GetFrameTime() < self->endTime) {
            goto checkCycle;
        }
    } else if (!done) {
        goto checkCycle;
    } else if (self->current->PlayMode() == MotionStep::Repeat) {
        ++self->completed;
        if (self->completed + 1 == self->repeats) {
            SetMotionBlendLoop(&self->primary, false);
            if (child >= 0) {
                SetMotionBlendLoop(&self->secondary, false);
            }
        }
        if (self->completed < self->repeats) {
            goto checkCycle;
        }
    }

    ++self->current;
    if (self->current->End()) {
        self->finished = true;
        if (self->expression) {
            SetMotionFaceAnimation(self->expression, -1);
        }
    } else {
        StartMotionStep(self);
    }

checkCycle:
    u8 atEnd = self->current->End();
    if (atEnd || (self->current->PlayMode() == MotionStep::Hold && done)) {
        ++self->cycle;
        if ((self->cycles && self->cycle < self->cycles) ||
            (self->until && GetFrameTime() < self->until)) {
            self->current = self->first;
            StartMotionStep(self);
        }
    }
}

void StartMotionStep(MotionSequence* self) {
    MotionBank* bank = &self->banks[self->current->Bank()];
    StartMotionBlend(&self->primary, self->model, bank->main, 0, self->current->Clip(), 0.0f,
                self->current->Blend());
    if (self->expression) {
        u32 id = self->current->Expression();
        if (id != 0xFFFFFFFF) {
            SetMotionFaceAnimation(self->expression, id);
        } else {
            SetMotionFaceAnimation(self->expression, -1);
        }
    }
    if (self->effect) {
        s32 id = self->current->Effect();
        if (id == -1) {
            SetAnimationEventTrack(self->effect, 0);
        } else {
            SetAnimationEventTrack(self->effect, GetAnimationEventTrack(id));
        }
    }
    s32 child = self->current->Child();
    if (child >= 0) {
        Skeleton* skeleton = (Skeleton*)bank->skeletons.At(child);
        bool restore = self->child && self->child->Compatible(skeleton);
        Playback saved;
        if (restore) {
            saved = *self->child->Player();
        }
        CreateModel(&self->child, skeleton, 0, self->storage);
        if (restore) {
            self->child->Restore(&saved);
        }
        StartMotionBlend(&self->secondary, self->child, bank->child, 0, child - 1, 0.0f,
                    self->current->Blend());
    } else {
        ReleaseModel(&self->child);
    }

    bool loop;
    switch (self->current->PlayMode()) {
    case MotionStep::Once:
    default:
        loop = false;
        break;
    case MotionStep::Hold:
        loop = true;
        break;
    case MotionStep::Repeat:
        self->completed = 0;
        self->repeats = self->current->Amount();
        if (!self->repeats) {
            self->repeats = self->defaultRepeats;
        }
        loop = self->repeats > 1;
        break;
    case MotionStep::Timed:
        self->endTime = self->current->Amount() * 10;
        loop = true;
        if (!self->endTime) {
            self->endTime = self->defaultTime + GetFrameTime();
        } else {
            self->endTime += GetFrameTime();
        }
        break;
    }
    SetMotionBlendLoop(&self->primary, loop);
    if (child >= 0) {
        SetMotionBlendLoop(&self->secondary, loop);
    }
    f32 speed;
    if ((self->current->motion >> 24) & 1) {
        speed = -1.0f;
    } else {
        speed = 1.0f;
    }
    if (self->current->motion & MotionStep::ScaleSpeed) {
        speed *= self->speed;
    }
    SetMotionBlendRate(&self->primary, speed);
    RewindMotionBlend(&self->primary);
    ApplyMotionBlend(&self->primary, self->model);
    if (child >= 0) {
        SetMotionBlendRate(&self->secondary, speed);
        RewindMotionBlend(&self->secondary);
        ApplyMotionBlend(&self->secondary, self->child);
    }
    if (self->current->motion & MotionStep::Flag21) {
        self->flag21 = true;
    } else {
        self->flag21 = false;
    }
    UpdateMotionAttachments(self);
}

void UpdateMotionAttachments(MotionSequence* self) {
    if (self->model) {
        self->model->Detach();
    }
    if (self->child) {
        if (self->object) {
            SetActorModelFirstObject(self->child, self->object, 1);
            self->model->AttachDefault(self->child);
        } else if (self->attachment) {
            self->child->Attach(self->attachment, FindFirstActorModelSection(self->child, 1));
            self->attachment->ClearAttachmentFlags(ActorModel::UpdateChild |
                                                   ActorModel::RenderChild);
            self->model->AttachDefault(self->child);
        }
    }
}
}
