#include "game/Field.h"
#include "game/Scene.h"

#ifdef AWL_HOST
#include "game/PetController.h"
#include "game/SaveGame.h"
typedef PetController VariantTask;
#else
struct VariantTask;
#endif
struct MotionPose;
struct PathModel;

struct ModelDraw : DrawTask {
    void* context;
};

extern "C" {
void LoadCatPalettes(s32);
void ReleaseCatPalettes(s32);
#ifdef AWL_HOST
void DrawCatModel(ResidentSlot*);
#else
void DrawCatModel(PathModel*);
#endif
void SetPetMotionState(VariantTask*, s32, u32, u32);
void RegisterDrawTask(DrawQueue&, DrawTask*, u32);
extern TaskManager* gTasksAlias;
#ifndef AWL_HOST
extern void* gSaveGame;
#endif
extern SceneController* gSceneController;

void QueueActorShadowDraw(ModelDraw* draw, void* model) {
    draw->context = model;
    RegisterDrawTask(*gTasksAlias, draw, 0x21);
}

static inline s32 SavedCatId() {
#ifdef AWL_HOST
    return gSaveGame->catId;
#else
    return Field<s32>(gSaveGame, 0x29A64);
#endif
}

void LoadScenePetTextures(bool saved, s32 id) {
    if (saved) {
        id = SavedCatId();
    }
    LoadCatPalettes(id);
}

bool IsTemporaryPetRoom() {
    s32 room = gSceneController->currentMode;
    if (room == 27 || room == 28 || room == 29 || room == 30 || room == 31 || room == 32) {
        return true;
    }
    return false;
}

void ReleaseScenePetTextures(bool saved, s32 id) {
    if (saved) {
        id = SavedCatId();
        if (id == -1) {
            return;
        }
    }
    ReleaseCatPalettes(id);
}

bool HasSavedPet() {
    s32 id = SavedCatId();
    if (id == 41 || id == 42 || id == 43) {
        return true;
    }
    return false;
}

s32 DrawCatActor(VariantTask* self, u32) {
#ifdef AWL_HOST
    DrawCatModel(self->model);
#else
    DrawCatModel(Field<PathModel*>(self, 0xC0));
#endif
    return 0;
}

void ResetPetMotionForHiding(VariantTask* self) {
    SetPetMotionState(self, 1, 1, 1);
}

MotionPose* DestroyActorMotionPose(MotionPose* pose, s16 deleteFlag) {
    if (pose && deleteFlag > 0) {
        operator delete(pose);
    }
    return pose;
}
}
