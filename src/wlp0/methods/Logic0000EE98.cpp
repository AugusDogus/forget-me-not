#include "game/ActorModel.h"
#include "wlp0/states/ObjectSyoDrink.h"

#ifdef AWL_HOST
#include "wlp0/MiniCostume.h"
typedef DrinkPlayer DrinkAction;

extern "C" {
u8 IsCurrentMotionFinished(const MotionSequence*);
void SetMotionSequenceWithObject(MotionSequence*, const MotionStep*, GplInstance*);
void UpdateMotionSequence(MotionSequence*);
void AdvanceCharacterFaceAnimation(MiniFace*);
}

void DrinkPlayer::Enter(s32 next) {
#else
extern "C" {
extern const void* drinkMotionSequences[4];
bool IsCurrentMotionFinished(void*);
void SetMotionSequenceWithObject(void*, const void*, GplInstance*);
void UpdateMotionSequence(void*);
void AdvanceCharacterFaceAnimation(void*);
}

struct DrinkAction : ObjectSyoDrink {
    s32 action, previous;
    u8 fieldC8[0xD8 - 0xC8];
    ActorModel* model;
    u8 fieldDC[0x118 - 0xDC];
    u8 motion[0x1E8 - 0x118];
    u8 face[0x220 - 0x1E8];
    GplInstance* item;
    u8 field224[8];
    u32 frame, stage;
    f32 angle, step;
    u32 ticks, pause;

    void Enter(s32 next) {
#endif
        previous = state;
        state = next;
        (this->*objectSyoDrinkTable0[state].enter)();
    }

#ifdef AWL_HOST
void DrinkPlayer::UpdateAngle(bool raise) {
        if (IsCurrentMotionFinished(&motion)) {
            SetMotionSequenceWithObject(&motion, drinkMotionSequences[1], item);
        }
#else
    void UpdateAngle(bool raise) {
        if (IsCurrentMotionFinished(motion)) {
            SetMotionSequenceWithObject(motion, drinkMotionSequences[1], item);
        }
#endif
        if (ticks < 6) {
            if (raise) {
                angle += step;
            } else {
                angle -= step;
            }
            ++ticks;
        }
    }

#ifdef AWL_HOST
void DrinkPlayer::Correct(u32 joint, f32 x) {
        ActorModel* model = costume.model;
#else
    void Correct(u32 joint, f32 x) {
#endif
        AnimationPose pose;
        Mtx matrix;
        pose.flags = 0;
        pose.SetEuler(x, 0.0f, 0.0f);
        PoseMatrix(&pose, matrix);
        model->SetCorrection(matrix, joint);
    }

#ifdef AWL_HOST
void DrinkPlayer::Apply(f32 lower, f32 upper) {
        UpdateMotionSequence(&motion);
        AdvanceCharacterFaceAnimation(&face);
#else
    void Apply(f32 lower, f32 upper) {
        UpdateMotionSequence(motion);
        AdvanceCharacterFaceAnimation(face);
#endif
        Correct(18, -upper);
        Correct(22, lower);
        Correct(33, lower);
    }

#ifdef AWL_HOST
void DrinkPlayer::ReturnTo(s32 next) {
#else
    void ReturnTo(s32 next) {
#endif
        UpdateAngle(false);
        if (stage || frame) {
            if (!frame) {
                --stage;
                frame = 9;
            }
            --frame;
            f32 upper = 30.0f * (frame + stage * 9) / 45.0f;
            f32 lower = -20.0f * (frame + stage * 9) / 45.0f;
            upper += angle;
            lower -= angle;
            Apply(lower, upper);
        } else {
            frame = stage = 0;
            angle = 0.0f;
        }
        if (!stage && !frame) {
            Enter(next);
        }
    }
#ifndef AWL_HOST
};
#endif

extern "C" {
s32 UpdateDrinkPlayerTilt(DrinkAction* self, StateEvent*) {
    self->UpdateAngle(true);
    if (self->frame < 9) {
        f32 upper = 30.0f * (self->frame + self->stage * 9) / 45.0f;
        f32 lower = -20.0f * (self->frame + self->stage * 9) / 45.0f;
        upper += self->angle;
        lower -= self->angle;
        self->Apply(lower, upper);
        ++self->frame;
    } else {
        self->Enter(4);
        ++self->stage;
        self->frame = 0;
    }
    return 0;
}

s32 UpdateDrinkPlayerHold(DrinkAction* self, StateEvent*) {
    self->UpdateAngle(true);
    f32 upper = 30.0f * self->stage / 5.0f;
    f32 lower = -20.0f * self->stage / 5.0f;
    upper += self->angle;
    lower -= self->angle;
    self->Apply(lower, upper);
    return 0;
}

s32 UpdateDrinkPlayerReturnToIdle(DrinkAction* self, StateEvent*) {
    self->ReturnTo(0);
    return 0;
}

s32 UpdateDrinkPlayerReturnToHold(DrinkAction* self, StateEvent*) {
    self->ReturnTo(4);
    return 0;
}

s32 UpdateDrinkPlayerFinalTilt(DrinkAction* self, StateEvent*) {
    self->UpdateAngle(true);
    if (self->frame < 9) {
        f32 upper = 30.0f * (self->frame + self->stage * 9) / 45.0f;
        f32 lower = -20.0f * (self->frame + self->stage * 9) / 45.0f;
        upper += self->angle;
        lower -= self->angle;
        self->Apply(lower, upper);
        ++self->frame;
    } else {
        if (self->pause++ < 15) {
            return 0;
        }
        ++self->stage;
        self->frame = 0;
        self->Enter(7);
    }
    return 0;
}
}
