#include "game/ActorModel.h"
#include "game/Camera.h"
#include "game/Field.h"

extern "C" {
void BeginShadowShader(s32);
void EndShadowShader();
MtxPtr GetCameraView(Camera*);

s32 DrawWildlifeActor(void* self) {
    BeginShadowShader(1);
    Field<ActorModel*>(self, 0x168)->Draw(GetCameraView(gCamera), 0);
    EndShadowShader();
    return 0;
}
}
