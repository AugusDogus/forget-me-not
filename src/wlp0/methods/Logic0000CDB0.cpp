#include "game/Camera.h"
#include "game/Field.h"
#include "dolphin/gx/GXStruct.h"

extern "C" {
MtxPtr GetCameraView(Camera*);
void DrawIconBillboard(void*, MtxPtr);

s32 DrawTombGhost(u8* self) {
    u8 alpha = self[0xD4];
    GXColor& color = Field<GXColor>(self, 0x9C);
    color.r = 255;
    color.g = 255;
    color.b = 255;
    color.a = alpha;
    DrawIconBillboard(self + 0x64, GetCameraView(gCamera));
    return 0;
}
}

struct EffectPair {
    s32 id;
    const void* first;
    const void* second;
};

extern "C" {
void ChangeMotionSequence(void*, const void*);
extern const EffectPair boardOpponentMotions[];

void StartBoardPlayerDefaultMotion(u8* self) {
    ChangeMotionSequence(self + 0x114, boardOpponentMotions[Field<s32>(self, 0xCC)].first);
}

void StartBoardPlayerDialogueMotion(u8* self) {
    ChangeMotionSequence(self + 0x114, boardOpponentMotions[Field<s32>(self, 0xCC)].second);
}
}
