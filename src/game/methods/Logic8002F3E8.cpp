#include "game/FaceAnimation.h"
#include "game/Field.h"

#ifdef AWL_HOST
#include "game/ResidentSlot.h"
#endif

extern "C" {
const AnimationPair* GetCharacterExpressionTable(void*, s32);
#ifdef AWL_HOST
u32 StartIndexTrack(IndexTrack*, FrameArchive*, u32, u32);
extern FrameArchive* characterEyes;
extern FrameArchive* characterMouth;

void SetCharacterFaceExpression(ResidentFace* self, s32 index) {
    AnimationPair& current = self->current;
    const AnimationPair& next = GetCharacterExpressionTable(self, self->character)[index];
#else
s32 StartIndexTrack(void*, s32, s32, s32);
extern s32 characterEyes;
extern s32 characterMouth;

void SetCharacterFaceExpression(u8* self, s32 index) {
    AnimationPair& current = Field<AnimationPair>(self, 0);
    const AnimationPair& next = GetCharacterExpressionTable(self, Field<s32>(self, 0x10))[index];
#endif

    s32 previousFirst = current.first;
    if (previousFirst != next.first) {
        current.first = next.first;
        if (current.first >= 0x3A) {
#ifdef AWL_HOST
            StartIndexTrack(&self->eyes, characterEyes, current.first - 0x3A, 0);
#else
            StartIndexTrack(self + 0x14, characterEyes, current.first - 0x3A, 0);
#endif
        }
    }

    s32 previousSecond = current.second;
    if (previousSecond != next.second) {
        current.second = next.second;
        if (current.second >= 0x24) {
#ifdef AWL_HOST
            StartIndexTrack(&self->mouth, characterMouth, current.second - 0x24, 0);
#else
            StartIndexTrack(self + 0x24, characterMouth, current.second - 0x24, 0);
#endif
        }
    }
}
}
