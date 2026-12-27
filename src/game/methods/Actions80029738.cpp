#include "game/FaceAnimation.h"
#include "game/Motion.h"

struct ActionState;
struct FrameArchive;
struct FrameTrack;

struct IndexTrack {
    FrameTrack* track;
    u32 start;
    f32 time;
    f32 speed;
};

struct CharacterFace {
    AnimationPair expression;
    s32 animation;
    FrameArchive* archive;
    s32 character;
    IndexTrack eyes;
    IndexTrack mouth;
};

extern "C" {
const MotionStep* SelectPoultryActionMotion(ActionState*, s32, u8, u8);
s32 GetPoultryMotionAction(ActionState*, s32);
void GetLivestockModelDimensions(s32, f32*, f32*, f32*, f32*);
s32 StartIndexTrack(IndexTrack*, FrameArchive*, s32, s32);
extern FrameArchive* characterEyes;
extern FrameArchive* characterMouth;

const MotionStep* SelectPoultryMotionForState(ActionState* self, s32 state, u8 alternate, u8 special) {
    return SelectPoultryActionMotion(self, GetPoultryMotionAction(self, state), alternate, special);
}

f32 GetLivestockModelHeight(s32 variant) {
    f32 height;
    GetLivestockModelDimensions(variant, NULL, &height, NULL, NULL);
    return height;
}

void SetMotionFaceAnimation(CharacterFace* self, s32 animation) {
    s32 previous = self->animation;
    self->animation = animation;
    if (self->animation < 0 || !self->archive) {
        if (previous != -1) {
            s32 eyes = self->expression.first;
            if (eyes >= 0x3A) {
                StartIndexTrack(&self->eyes, characterEyes, eyes - 0x3A, 0);
            }
            s32 mouth = self->expression.second;
            if (mouth >= 0x24) {
                StartIndexTrack(&self->mouth, characterMouth, mouth - 0x24, 0);
            }
        }
    } else {
        StartIndexTrack(&self->eyes, self->archive, self->animation, 0);
        StartIndexTrack(&self->mouth, self->archive, self->animation, 1);
    }
}
}
