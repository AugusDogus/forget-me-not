#include "game/ActorModel.h"
#include "game/Field.h"
#include "game/Task.h"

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

bool HasHighPartnerAffection(void* self) {
    return Field<u8>(self, 0x1D) >= 0x50U;
}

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

void ResetPetForChapter(void* self) {
    Field<s32>(self, 0x6C) = 0;
    Field<s32>(self, 0x70) = 5;
    PlacePetAtDefaultSpawn(self);
}
}

struct ActorDrawModel {
    u32 field00;
    ActorModel* model;
};

struct ActorModelDraw : DrawTask {
    virtual s32 Draw(u32);
    ActorDrawModel* character;
};

s32 ActorModelDraw::Draw(u32) {
    SetDisplayMatrix(1, GetShadowLightViewMatrix());
    character->model->Render();
    return 0;
}
