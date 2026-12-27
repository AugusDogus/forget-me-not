#include "game/ActorModel.h"
#include "game/Camera.h"
#include "game/Field.h"
#ifdef AWL_HOST
#include "game/WildlifeActor.h"
#endif

extern "C" {
void BeginShadowShader(s32);
void EndShadowShader();
MtxPtr GetCameraView(Camera*);

s32 DrawWildlifeActor(void* self) {
    BeginShadowShader(1);
#ifdef AWL_HOST
    static_cast<Wildlife::Actor*>(self)->body.model->Draw(GetCameraView(gCamera), 0);
#else
    Field<ActorModel*>(self, 0x168)->Draw(GetCameraView(gCamera), 0);
#endif
    EndShadowShader();
    return 0;
}
}
