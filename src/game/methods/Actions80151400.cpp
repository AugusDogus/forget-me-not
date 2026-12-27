#include "game/ActorModel.h"
#include "game/Field.h"
#include "game/Task.h"
#ifdef AWL_HOST
#include "game/Affection.h"
#include "game/PetSave.h"
#endif

struct WindSway {
    enum Mode { Periodic, Spatial };

    virtual ~WindSway();
    Mode mode;
    s32 frame;
    s32 period;
    Vec axis;
    Vec direction;
    f32 amplitude;
    Vec first;
    Vec second;
    f32 blend;
};

extern "C" {
void BeginMapTextureUpdate();
void FinishMapTextureUpdate();
void ReleaseMotionSlot(s32);
void ReleaseWildAnimalModels();
MtxPtr GetShadowLightViewMatrix();
void PlacePetAtDefaultSpawn(void*);

WindSway* SetWindSwayMode(WindSway* self, WindSway::Mode mode) {
    self->frame = 0;
    self->mode = mode;
    return self;
}

WindSway* AdvanceWindSwayFrame(WindSway* self) {
    ++self->frame;
    if (self->frame >= self->period) {
        self->frame = 0;
    }
    return self;
}

#ifdef AWL_HOST
bool HasHighPartnerAffection(const Affection* self) {
    return self->points >= 80;
}
#else
bool HasHighPartnerAffection(void* self) {
    return Field<u8>(self, 0x1D) >= 0x50U;
}
#endif

void BeginExtraFileUpdate() {
    BeginMapTextureUpdate();
}

void FinishExtraFileUpdate() {
    FinishMapTextureUpdate();
}

void ReleaseWildlifeResources() {
    ReleaseWildAnimalModels();
    ReleaseMotionSlot(0x43);
    ReleaseMotionSlot(0x46);
    ReleaseMotionSlot(0x45);
    ReleaseMotionSlot(0x44);
    ReleaseMotionSlot(0x48);
}

#ifdef AWL_HOST
void ResetPetForChapter(PetSave* self) {
    self->timer = 0;
    self->interval = 5;
#else
void ResetPetForChapter(void* self) {
    Field<s32>(self, 0x6C) = 0;
    Field<s32>(self, 0x70) = 5;
#endif
    PlacePetAtDefaultSpawn(self);
}
}

#ifdef AWL_HOST
#include "game/ResidentSlot.h"
#else
struct ActorDrawModel {
    u32 field00;
    ActorModel* model;
};

struct ActorModelDraw : DrawTask {
    virtual s32 Draw(u32);
    ActorDrawModel* character;
};
#endif

s32 ActorModelDraw::Draw(u32) {
    SetDisplayMatrix(1, GetShadowLightViewMatrix());
    character->model->Render();
    return 0;
}
