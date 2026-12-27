#include "game/Camera.h"
#include "game/CollisionEdge.h"
#include "game/Geometry.h"
#include "game/Task.h"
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

    s32 FindCell(const Vec* point) const {
        const VisibilityNode* node = FindLeaf(point);
        for (s32 i = 0; i < node->count; i++) {
            u32 id = data->indices[node->first + i];
            if (Contains(id, point, 0.0f))
                return id;
        }
        return -1;
    }
};

struct FrustumPlane {
    Vec point;
    Vec normal;
};

extern "C" {
extern VisibilityMap visibilityMap;
extern u32 cameraVisibilityCell;
extern FrustumPlane occlusionFrustumPlanes[6];
MtxPtr GetCameraView(Camera*);
Vec* GetCameraPosition(Camera*);
}

struct VisibilityObject {
    Vec center;
    f32 radius;
    f32 height;
    VisibilityHits hits;
    f32 distance;

    bool InFrustum(f32 limit) const {
        Vec delta;
        Vec position;
        PSMTXMultVec(GetCameraView(gCamera), &center, &position);
#ifdef AWL_HOST
        position.x /= awl::gx::display().scale();
#endif
        for (s32 i = 0; i < 6; i++) {
            PSVECSubtract(&position, &occlusionFrustumPlanes[i].point, &delta);
            if (!(PSVECDotProduct(&delta, &occlusionFrustumPlanes[i].normal) < limit))
                return false;
        }
        return true;
    }

    bool CellVisible() const {
        if (!visibilityMap.data)
            return true;
        if (cameraVisibilityCell == -1)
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

extern "C" void CollectVisibilityCellHits(const VisibilityMap* map, const Vec* point, f32 radius,
                            VisibilityHits* hits) {
    hits->count = 0;
    const VisibilityNode* node = map->FindLeaf(point);
    for (s32 i = 0; i < node->count; i++) {
        u32 id = map->data->indices[node->first + i];
        if (map->Contains(id, point, radius)) {
            hits->ids[hits->count++] = id;
            if (hits->count >= 4)
                break;
        }
    }
}

static inline void UpdateVisibilityCell(const Vec* eye) {
    if (visibilityMap.data) {
        cameraVisibilityCell = visibilityMap.FindCell(eye);
        if (cameraVisibilityCell != -1) {
            const VisibilityCell* cell = &visibilityMap.data->cells[cameraVisibilityCell];
            Vec triangle[3];
            for (s32 i = 0; i < 3; ++i) {
                cell->vertices[i].Get(&triangle[i]);
            }
            if (eye->y - TriangleHeight(triangle, eye) >= 100.0f) {
                cameraVisibilityCell = -1;
            }
        }
    }
}

extern "C" s32 UpdateCameraVisibilityCell(TaskLinks* task) {
    UpdateVisibilityCell(GetCameraPosition(gCamera));
    gTasks->DrawQueue::Register(task, 0x7FFF);
    return 0;
}

extern "C" void InitVisibilityObject(VisibilityObject* object, const Bounds* bounds) {
    object->center.x = bounds->center.x;
    object->center.y = bounds->center.y;
    object->center.z = bounds->center.z;
    object->radius = bounds->radius;
    object->height = bounds->height;
    f32 radius = bounds->radiusXZ;
    if (!visibilityMap.data) {
        object->hits.count = 0;
        return;
    }
    CollectVisibilityCellHits(&visibilityMap, &object->center, radius, &object->hits);
    object->distance = object->height;
}

extern "C" bool IsVisibilityObjectInFrustum(const VisibilityObject* object) {
    f32 radius = object->radius;
    if (radius < 0.0f)
        return true;
    if (!object->InFrustum(radius))
        return false;
    return true;
}

extern "C" bool IsVisibilityObjectVisible(const VisibilityObject* object) {
    f32 radius = object->radius;
    if (radius < 0.0f)
        return true;
    if (!object->InFrustum(radius))
        return false;
    return static_cast<bool>(object->CellVisible());
}
