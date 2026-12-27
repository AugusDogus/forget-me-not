#include "game/FaceAnimation.h"
#include "game/Field.h"

extern "C" {
const AnimationPair* GetCharacterExpressionTable(void*, s32);
s32 StartIndexTrack(void*, s32, s32, s32);
extern s32 characterEyes;
extern s32 characterMouth;

void SetCharacterFaceExpression(u8* self, s32 index) {
    AnimationPair& current = Field<AnimationPair>(self, 0);
    const AnimationPair& next = GetCharacterExpressionTable(self, Field<s32>(self, 0x10))[index];

    s32 previousFirst = current.first;
    if (previousFirst != next.first) {
        current.first = next.first;
        if (current.first >= 0x3A) {
            StartIndexTrack(self + 0x14, characterEyes, current.first - 0x3A, 0);
        }
    }

    s32 previousSecond = current.second;
    if (previousSecond != next.second) {
        current.second = next.second;
        if (current.second >= 0x24) {
            StartIndexTrack(self + 0x24, characterMouth, current.second - 0x24, 0);
        }
    }
}
}
