#include "game/Camera.h"
#include "game/DisplayObject.h"
#include "game/Wind.h"
#ifdef AWL_HOST
#include "game/Task.h"
#endif

struct SceneGroup {
    u32 model;
    u16 id;
    u16 mode;
    u32 flags;
};

struct InstanceList {
    MtxPtr* transforms;
    Vec* scales;
    u32 count;
    u32 capacity;
};

struct SceneInstances {
#ifdef AWL_HOST
    virtual ~SceneInstances();
#endif
    u32 count;
    SceneGroup* groups;
    InstanceList* lists;
};

#ifdef AWL_HOST
// PlantGraphics owns both trees and shares the display-object array with
// the other map passes.
struct SceneRenderer : Task {
    GplResource* resource;
    GplInstance** models;
    u32 count;
    void* variants;
#else
struct SceneRenderer {
    u8 prefix[0x50];
    GplInstance** models;
    u8 data[8];
#endif
    void* mainTree;
    void* extraTree;
};

extern "C" {
extern SceneInstances* plantGraphicsTable;
extern Mtx plantBillboardRotation;
MtxPtr GetCameraView(Camera*);
double atan2(double, double);
void DrawPlantTree(SceneRenderer*, void*);

static inline void DrawSceneInstance(const SceneGroup* group, InstanceList* list, u32 j, Mtx output,
                                     Mtx transform) {
    const Vec& scale = list->scales[j];
    MtxPtr matrix = list->transforms[j];
    // The fixed scene table contains modes 0, 1, and 2.
    switch (group->mode) {
    case 2:
        PSMTXScale(transform, scale.x, scale.y, scale.z);
        PSMTXConcat(plantBillboardRotation, transform, transform);
        PSMTXTransApply(transform, transform, matrix[0][3], matrix[1][3], matrix[2][3]);
        ApplyPlantWindTransform(Wind::Manager::Instance(), transform, output);
        break;
    case 1:
        ApplyPlantWindTransform(Wind::Manager::Instance(), matrix, output);
        break;
    case 0:
        PSMTXCopy(matrix, output);
        break;
    }
    DrawInstance(output);
}

s32 DrawPlantInstances(SceneRenderer* self) {
    Mtx output;
    Mtx transform;
    Vec facing = {0.0f, 0.0f, -1.0f};
    PSMTXMultVecSR(GetCameraView(gCamera), &facing, &facing);
    if (0.0f != facing.x || 0.0f != facing.z) {
        PSMTXRotRad(plantBillboardRotation, 'y', -static_cast<f32>(atan2(-facing.x, -facing.z)));
    } else {
        PSMTXIdentity(plantBillboardRotation);
    }
    for (u32 i = 0; i < plantGraphicsTable->count; ++i) {
        plantGraphicsTable->lists[i].count = 0;
    }
    DrawPlantTree(self, self->mainTree);
    if (self->extraTree) {
        DrawPlantTree(self, self->extraTree);
    }
    InstanceList* list;
    const SceneGroup* group;
    for (u32 i = 0; i < plantGraphicsTable->count; ++i) {
        list = &plantGraphicsTable->lists[i];
        if (!list->count) {
            continue;
        }
        group = &plantGraphicsTable->groups[i];
        BeginInstances(self->models[group->model]);
        for (u32 j = 0; j < list->count; ++j) {
            DrawSceneInstance(group, list, j, output, transform);
        }
        EndInstances();
    }
    return 0;
}
}
