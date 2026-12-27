#include "game/CollisionEdge.h"
#include "game/Field.h"
#include "game/Screen.h"
#include "game/SkyTasks.h"
#ifdef AWL_HOST
#include "game/DvdErrorScreen.h"
#include "game/TextureRenderer.h"
#else
struct TextureRenderer : DrawTask {
    bool active;
    f32 projection[4][4];
    u16 screenWidth;
    u16 screenHeight;
    u32 width;
    u32 height;
    GXTexFmt format;
    u8* pixels;
};
#endif

struct OcclusionManager : Task {
    bool active;
};

struct DvdErrorScreen;

struct VisibilityData;

struct VisibilityMap {
    const VisibilityData* data;
    LineXZ (*edges)[4];
};

struct VisibilityHits {
    u32 ids[4];
    u32 count;
};

struct VisibilityObject {
    Vec center;
    f32 radius;
    f32 height;
    VisibilityHits hits;
    f32 distance;
};

extern "C" {
s32 DVDGetDriveStatus();
void RegisterDrawTask(DrawQueue&, DrawTask*, u32);
void RegisterUpdateTask(UpdateQueue&, UpdateTask*, u32);
s32 FindVisibilityCell(const VisibilityMap*, const Vec*);
void QueueScreenSyncWork(Screen::Queue*, SkySample*);
void ClearScreenRequestLinks(IntrusiveList<SkySample>*);
void InitializeDisplayState();
void DisableDisplayFileCache();
void ResetManualTexCoordScales();
void ClearTevSwapMask();
void InitializeDisplayLighting();
void InitializeTextureCacheRegions();
extern Screen* gScreenAlias;
extern TaskManager* gTasksAlias;
extern VisibilityMap visibilityMap;

void ReleaseTextureRenderer(TextureRenderer* renderer) {
    if (renderer->active) {
        renderer->active = false;
        delete[] renderer->pixels;
    }
}

s32 SetOcclusionDrawDepthMode(OcclusionManager*, u32) {
    GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
    return 0;
}

VisibilityObject* ConstructVisibilityObject(VisibilityObject* object) {
    object->radius = -1.0f;
    object->hits.count = 0;
    return object;
}

VisibilityObject* DestroyVisibilityObject(VisibilityObject* object, s16 deleteFlag) {
    if (object && deleteFlag > 0) {
        ::operator delete(object);
    }
    return object;
}

void ReleaseVisibilityMap(OcclusionManager*) {
    if (visibilityMap.data) {
        visibilityMap.data = NULL;
        delete[] visibilityMap.edges;
    }
}

s32 GetWorldVisibilityCell(const OcclusionManager*, const Vec& point) {
    return FindVisibilityCell(&visibilityMap, &point);
}

void QueueTextureRenderer(TextureRenderer* renderer) {
    RegisterDrawTask(*gTasksAlias, renderer, 0x800);
}

s32 QueueOcclusionLateUpdate(OcclusionManager* manager, u32) {
    if (!manager->active) {
        return 0;
    }
    RegisterUpdateTask(*gTasksAlias, manager, 5);
    return 0;
}

s32 PollDvdDriveStatus(DvdErrorScreen* screen) {
    s32 status = DVDGetDriveStatus();
#ifdef AWL_HOST
    screen->status = status;
#else
    Field<s32>(screen, 4) = status;
#endif
    return status;
}

void SubmitSkySample(SkySample* sample, s32 x, s32 y) {
    sample->x = x;
    sample->y = y;
    QueueScreenSyncWork(&gScreenAlias->queue, sample);
}

void ClearScreenRequestQueue(Screen::Queue* queue) {
#ifdef AWL_HOST
    queue->requests.ClearLinks();
#else
    ClearScreenRequestLinks(&Field<IntrusiveList<SkySample> >(queue, 4));
#endif
}

void InitializeGameGraphics() {
    DisableDisplayFileCache();
    InitializeDisplayState();
    InitializeDisplayLighting();
    InitializeTextureCacheRegions();
    ResetManualTexCoordScales();
    ClearTevSwapMask();
}
}
