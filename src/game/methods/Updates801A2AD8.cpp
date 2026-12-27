#include "game/Field.h"
#include "game/Light.h"
#include "game/LinkWorker.h"
#include "game/LinkProtocol.h"

#ifdef AWL_HOST
#include "game/SaveGame.h"
#endif

struct DialogWindow;
struct EraseProjection;

extern "C" {
void GBAInit();
s64 OSGetTime();
void PSMTXTranspose(const Mtx src, Mtx dest);
void CloseDialogueWindow(DialogWindow*);
void ResetLinkCommandQueue();
void BuildLightPerspectiveMatrix(Mtx, f32, f32, f32, f32, f32, f32);
extern GXTexObj* materialTextureSlots[8];
LinkWorker linkWorker;
extern Mtx lbl_803179C0;
extern DialogWindow* gDialogTask;
#ifndef AWL_HOST
extern u8* gSaveGame;
#endif

s32 lbl_80349580;
LinkWorker* gGbaLinkWorker;
f32 lbl_803495B0;
f32 lbl_803495B4;

void TransformLightToView(Light* light, Mtx view) {
    Mtx matrix;
    PoseMatrix(&light->pose, matrix);
    if (light->parent) {
        PSMTXConcat(light->parent, matrix, matrix);
    }
    PSMTXConcat(view, matrix, matrix);
    PSMTXMultVec(matrix, &light->position, &light->viewPosition);
    PSMTXInverse(matrix, matrix);
    PSMTXTranspose(matrix, matrix);
    PSMTXMultVec(matrix, &light->direction, &light->viewDirection);
}

void SetLinkPoints(LinkSource*, u32 points) {
#ifdef AWL_HOST
    gSaveGame->linkPoints = points;
#else
    Field<u32>(gSaveGame, 0x299F8) = points;
#endif
}

void SetLinkPeerId(LinkSource*, u32 peerId) {
#ifdef AWL_HOST
    gSaveGame->linkPeerId = peerId;
#else
    Field<u32>(gSaveGame, 0x299F0) = peerId;
#endif
}

void InitializeGbaLinkWorker() {
    gGbaLinkWorker = &linkWorker;
    if (lbl_80349580 == 0) {
        GBAInit();
        lbl_80349580 = 1;
    }
    gGbaLinkWorker->running = 0;
    ResetLinkCommandQueue();
    gGbaLinkWorker->localId = 0;
    gGbaLinkWorker->firstId = 0;
    gGbaLinkWorker->secondId = 0;
}

static inline void ResetLinkDialog(GameLink* link) {
    link->dialogStart = OSGetTime();
    link->shown = false;
    CloseDialogueWindow(gDialogTask);
}

void SetupGameLinkConnectDialog(GameLink* link) {
    ResetLinkDialog(link);
}

void SetupGameLinkHeaderDialog(GameLink* link) {
    ResetLinkDialog(link);
}

void SetupGameLinkReplyDialog(GameLink* link) {
    ResetLinkDialog(link);
}

void SetupGameLinkConfirmDialog(GameLink* link) {
    ResetLinkDialog(link);
}

void SetupGameLinkDecisionDialog(GameLink* link) {
    ResetLinkDialog(link);
}

void SetupGameLinkDataDialog(GameLink* link) {
    ResetLinkDialog(link);
}

void SetupGameLinkErrorDialog(GameLink* link) {
    ResetLinkDialog(link);
}

}

#include "game/DisplayObject.h"
#include "game/DrawModifier.h"

#ifdef AWL_HOST
#include "sdk/water.h"
#else
struct FoamSurface : DrawModifier {
    virtual ~FoamSurface() {}
    void Apply();
    void Reset();
    s32 field04;
    GXTexObj texture;
};
#endif

struct LampShader : DrawModifier {
    virtual ~LampShader();
    void Apply();
    void Reset();
    GXTexObj texture;
};

extern "C" {
void SetDisplayMaterialCallback(MaterialCallback);
void ConfigureFoamSurfaceMaterial(MaterialState*);
void ConfigureLampOverlayMaterial(MaterialState*);

void ApplyFoamSurfaceShader(FoamSurface* surface) {
    SetDisplayMaterialCallback(ConfigureFoamSurfaceMaterial);
    materialTextureSlots[0] = &surface->texture;
}

void ApplyLampOverlayShader(LampShader* lamp) {
    SetDisplayMaterialCallback(ConfigureLampOverlayMaterial);
    materialTextureSlots[0] = &lamp->texture;
}

void InitializeEraseProjection(EraseProjection*, u32 width, u32 height, f32 fov, f32 aspect) {
    BuildLightPerspectiveMatrix(lbl_803179C0, fov, aspect, 0.5f, 0.5f, 0.5f, 0.5f);
    lbl_803495B0 = (f32)width;
    lbl_803495B4 = (f32)height;
}
}
