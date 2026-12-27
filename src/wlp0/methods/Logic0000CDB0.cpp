#include "game/Camera.h"
#ifdef AWL_HOST
#include "wlp0/states/ObjectSyoMini.h"
#endif
#include "game/Field.h"
#include "dolphin/gx/GXStruct.h"

extern "C" {
MtxPtr GetCameraView(Camera*);
void DrawIconBillboard(void*, MtxPtr);

#ifdef AWL_HOST
s32 DrawTombGhost(MiniGhost* self) {
    self->sprite.color.a = self->alpha;
    DrawIconBillboard(&self->sprite, GetCameraView(gCamera));
    return 0;
}
#else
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
#endif
}

#ifdef AWL_HOST
#include "wlp0/states/MiniStates8036F410.h"
struct EffectPair {
    s32 id;
    const MotionStep* first;
    const MotionStep* second;
};
extern "C" {
extern const EffectPair boardOpponentMotions[];
void ChangeMotionSequence(MiniMotion*, const MotionStep*);

void StartBoardPlayerDefaultMotion(MiniStates8036F410* self) {
    ChangeMotionSequence(&self->motion, boardOpponentMotions[self->index].first);
}

void StartBoardPlayerDialogueMotion(MiniStates8036F410* self) {
    ChangeMotionSequence(&self->motion, boardOpponentMotions[self->index].second);
}
}
#else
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
#endif
