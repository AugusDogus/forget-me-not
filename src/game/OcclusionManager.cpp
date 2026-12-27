#include "game/ShadowCamera.h"
#include "game/Camera.h"
#include "game/CameraFrustum.h"
#include "game/CollisionEdge.h"
#include "game/Geometry.h"
#include "game/Task.h"
#include "game/Memory.h"
#include "game/VisibilityData.h"
#ifdef AWL_HOST
#include "sdk/gx_display.h"
#endif

struct VisibilityHits {
    u32 ids[4];
    u32 count;
};

struct VisibilityMap {
    const VisibilityData* data;
    LineXZ (*edges)[4];

    const VisibilityNode* FindLeaf(const Vec* point) const {
        s16 index = 0;
        const VisibilityNode* node;
        for (;;) {
            node = &data->nodes[index];
            if (node->first != -1)
                break;
            f32 x = node->x / 10.0f;
            f32 z = node->z / 10.0f;
            if (point->x < x) {
                index = point->z < z ? node->children[0] : node->children[2];
            } else {
                index = point->z < z ? node->children[1] : node->children[3];
            }
        }
        return node;
    }

    bool Contains(u32 cell, const Vec* point, f32 radius) const {
        s32 count = data->cells[cell].count;
        const LineXZ* lines = edges[cell];
        for (s32 i = 0; i < count; i++) {
            if (lines[i].DistanceXZ(point) > radius)
                return false;
        }
        return true;
    }
};

struct FrustumPlane {
    Vec point;
    Vec normal;
};

extern "C" {
VisibilityMap visibilityMap;
u32 cameraVisibilityCell;
FrustumPlane occlusionFrustumPlanes[6];
MtxPtr GetCameraView(Camera*);
void CollectVisibilityCellHits(const VisibilityMap*, const Vec*, f32, VisibilityHits*);
void BuildVisibilityCellEdges(LineXZ*, const VisibilityCell*);
}

struct OcclusionManager;
extern "C" {
extern OcclusionManager* gOcclusionManager;
void LoadDefaultVisibilityMap(OcclusionManager*);
void LoadVisibilityMap(OcclusionManager*, const VisibilityData*);
void ReleaseVisibilityMap(OcclusionManager*);
}

struct OcclusionManager : Task, Singleton<OcclusionManager, &gOcclusionManager> {
    OcclusionManager();
    ~OcclusionManager();
    virtual s32 BeginUpdate(u32 events);
    virtual s32 LateUpdate(u32 events);
    virtual s32 Draw(u32 events);
    bool active;
};

OcclusionManager::OcclusionManager() : Singleton<OcclusionManager, &gOcclusionManager>(this) {
    visibilityMap.data = NULL;
    LoadDefaultVisibilityMap(this);
    active = false;
    gTasks->Register(this, 0x101);
}

OcclusionManager::~OcclusionManager() {
    ReleaseVisibilityMap(this);
}

struct VisibilityQuery {
    VisibilityHits hits;
    f32 distance;

    bool CellVisible() const {
        if (!visibilityMap.data)
            return true;
        if (cameraVisibilityCell == u32(-1))
            return true;
        if (!hits.count)
            return true;
        f32 limit = distance;
        if (limit < 0.0f)
            limit = 0.0f;
        for (u32 i = 0; i < hits.count; ++i) {
            const VisibilityData* const data = visibilityMap.data;
            if (data->distances[(u8)hits.ids[i] + (u8)cameraVisibilityCell * data->count] / 10.0f <=
                limit) {
                return true;
            }
        }
        return false;
    }
};

extern "C" {
extern CameraFrustum lbl_80315768;
extern const u32 lbl_8026AB88[6][3];
}

extern "C" void BuildOcclusionFrustum(OcclusionManager*, f32 fov, f32 aspect) {
    BuildCameraFrustum(&lbl_80315768, fov, aspect, 0.3f, 1024.0f);
    const Vec* a;
    const Vec* b;
    const Vec* c;
    FrustumPlane* plane;
    Vec* unit;
    Vec inside;
    inside.x = 0.0f;
    inside.y = 0.0f;
    inside.z = -512.5f;
    for (s32 i = 0; i < 6; ++i) {
        const Vec* corners = GetCameraFrustumCorners(&lbl_80315768);
        c = &corners[lbl_8026AB88[i][2]];
        a = &corners[lbl_8026AB88[i][0]];
        b = &corners[lbl_8026AB88[i][1]];
        Vec normal, ac, ab, delta;
        PSVECSubtract(b, a, &ab);
        PSVECSubtract(c, a, &ac);
        PSVECCrossProduct(&ab, &ac, &normal);

        plane = &occlusionFrustumPlanes[i];
        unit = &plane->normal;
        PSVECNormalize(&normal, unit);
        plane->point.x = a->x;
        plane->point.y = a->y;
        plane->point.z = a->z;
        PSVECSubtract(&inside, &plane->point, &delta);
        if (PSVECDotProduct(unit, &delta) >= 0.0f) {
            plane->normal.x *= -1.0f;
            plane->normal.y *= -1.0f;
            plane->normal.z *= -1.0f;
        }
    }
}

#ifdef AWL_HOST
static inline bool InFrustum(const Vec* center, f32 limit, f32 width = awl::gx::display().scale()) {
#else
static inline bool InFrustum(const Vec* center, f32 limit) {
#endif
    Vec delta;
    Vec position;
    PSMTXMultVec(GetCameraView(gCamera), center, &position);
#ifdef AWL_HOST
    // Test in the original frustum's coordinates. Keeping the sphere radius
    // unchanged errs on the side of drawing at the widened left/right edges.
    position.x /= width;
#endif
    for (s32 i = 0; i < 6; i++) {
        PSVECSubtract(&position, &occlusionFrustumPlanes[i].point, &delta);
        if (!(PSVECDotProduct(&delta, &occlusionFrustumPlanes[i].normal) < limit))
            return false;
    }
    return true;
}

#ifdef AWL_HOST
extern "C" bool AwlInOriginalFrustum(const Bounds* bounds) {
    return InFrustum(&bounds->center, bounds->radius, 1.0f);
}
#endif

static inline bool IsVisible(const Vec* point, f32 height, f32 radius) {
    if (!visibilityMap.data)
        return true;
    if (cameraVisibilityCell == u32(-1))
        return true;
    VisibilityQuery query;
    CollectVisibilityCellHits(&visibilityMap, point, radius, &query.hits);
    query.distance = height;
    return query.CellVisible();
}

extern "C" bool AreBoundsInFrustum(OcclusionManager*, const Bounds* bounds) {
    return InFrustum(&bounds->center, bounds->radius);
}

extern "C" bool IsSphereInShadowView(OcclusionManager*, const Vec* point, f32 radius) {
    Vec position;
    PSMTXMultVec(GetShadowLightViewMatrix(), point, &position);
    const ShadowExtents* limits = GetShadowExtents();
    if (position.x + radius <= -limits->halfWidth || position.x - radius >= limits->halfWidth ||
        position.y + radius <= -limits->halfHeight || position.y - radius >= limits->halfHeight)
        return false;
    return true;
}

extern "C" void LoadDefaultVisibilityMap(OcclusionManager* self) {
    LoadVisibilityMap(self, &lbl_80281FAC);
}

extern "C" void LoadVisibilityMap(OcclusionManager*, const VisibilityData* data) {
    visibilityMap.data = data;
    visibilityMap.edges = reinterpret_cast<LineXZ(*)[4]>(
        new ("Occlusion.cpp", 486) LineXZ[visibilityMap.data->count * 4]);
    for (u32 i = 0; i < visibilityMap.data->count; ++i) {
        BuildVisibilityCellEdges(visibilityMap.edges[i], &visibilityMap.data->cells[i]);
    }
}

extern "C" bool IsVisibilityCellVisible(OcclusionManager*, u32 cell, f32 distance) {
    if (cell == u32(-1))
        return true;
    VisibilityQuery query;
    query.hits.ids[0] = cell;
    query.hits.count = 1;
    query.distance = distance;
    return query.CellVisible();
}

extern "C" bool AreBoundsVisible(OcclusionManager*, const Bounds* bounds) {
    if (!InFrustum(&bounds->center, bounds->radius))
        return false;
    return static_cast<bool>(IsVisible(&bounds->center, bounds->height, bounds->radiusXZ));
}

extern "C" void BuildVisibilityCellEdges(LineXZ* lines, const VisibilityCell* cell) {
    for (u32 i = 0; i < u32(cell->count); ++i) {
        Vec start, end;
        u32 j = (i + 1) % cell->count;
        cell->Get(i, &start);
        cell->Get(j, &end);
        lines[i].SetLine(&end, &start);
    }
}

extern "C" s32 FindVisibilityCell(const VisibilityMap* map, const Vec* point) {
    const VisibilityNode* node = map->FindLeaf(point);
    for (s32 i = 0; i < node->count; i++) {
        u32 id = map->data->indices[node->first + i];
        if (map->Contains(id, point, 0.0f))
            return id;
    }
    return -1;
}

#ifdef AWL_HOST
#include "sdk/boot.h"
extern "C" void AwlCreateOcclusionManager(const char* source, int line) {
    new (source, line) OcclusionManager;
}

extern "C" bool HasVisibilityMap(OcclusionManager*) {
    return visibilityMap.data != NULL;
}

extern "C" void SetOcclusionActive(OcclusionManager* self, bool active) {
    self->active = active;
}
#endif
