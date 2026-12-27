#include "game/ActorModel.h"
#include "game/Camera.h"
#include "game/Field.h"
#include "game/Geometry.h"
#include "game/MapWorld.h"
#include "game/ObjectTree.h"

struct FieldGeometry {
    u16 shadow;
    u16 collision;
#ifdef AWL_HOST
    u8 obstacle;
    u8 section;
#else
    u16 section;
#endif
    u16 alpha;
};

struct GeometryRow {
    u32 id;
    FieldGeometry geometry;
};

struct GeometryTable {
#ifdef AWL_HOST
    virtual ~GeometryTable();
#endif
    u32 count;
    const GeometryRow* rows;
    void* field08;
    u32 idCount;
    const u32* indices;

    u32 Index(u32 id) const {
        if (id >= idCount) {
            return -1;
        }
        return indices[id];
    }

    const FieldGeometry* Lookup(u32 id) const {
        u32 index = Index(id);
        if (index == -1) {
            return NULL;
        }
        return &rows[index].geometry;
    }
};

#ifdef AWL_HOST
#include "sdk/field_objects.h"
typedef CollisionItem FieldItem;
#else
struct VisibilityObject {
    Vec center;
    f32 radius;
    f32 height;
    u32 hits[4];
    u32 count;
    f32 distance;
};

struct FieldItem {
    u8 data[0xBC];
    s32 condition;
    VisibilityObject visibility;
};
#endif

struct FieldTree : ObjectTree {
    FieldItem* items;

    FieldItem* Item(u32 i) {
        return &items[i];
    }
};

struct FieldModel {
    ActorModel* model;
    u32 field04;
};

struct OcclusionManager;
struct VariantTable;

inline Bounds::Bounds(f32 x1, f32 y1, f32 z1, f32 x2, f32 y2, f32 z2) {
    Set(x1, y1, z1, x2, y2, z2);
}

// The item array follows the tree in depth-first order. Skipping a branch consumes its entire count.
struct FieldCursor {
    struct Frame {
        ObjectNode* node;
        u32 branch;
    };

    s32 depth;
    u32 offset;
    Frame stack[16];

    FieldCursor() : depth(-1) {}

    void Begin(ObjectNode* root) {
        depth = 0;
        stack[0].node = root;
        stack[0].branch = 0;
        offset = 0;
    }

    void Push(ObjectNode* node) {
        ++depth;
        stack[depth].node = node;
        stack[depth].branch = 0;
    }

    ObjectNode* Current() const {
        if (depth < 0) {
            return 0;
        }
        return stack[depth].node;
    }

    u32 Offset() const {
        return offset;
    }

    void Pop() {
        ObjectNode* node = stack[depth].node;
        if (node->Leaf()) {
            offset += node->count;
        }
        --depth;
        if (depth >= 0) {
            ++stack[depth].branch;
        }
    }

    void Skip() {
        if (depth < 0) {
            return;
        }
        offset += stack[depth].node->count;
        --depth;
        if (depth >= 0) {
            ++stack[depth].branch;
        }
        Next();
    }

    void Next() {
        while (depth >= 0) {
            Frame& frame = stack[depth];
            while (frame.branch < 4) {
                ObjectNode* child = frame.node->Child(frame.branch);
                if (child) {
                    Push(child);
                    return;
                }
                ++frame.branch;
            }
            Pop();
        }
    }
};

extern "C" {
extern u8 lbl_802E9038[11];
extern FieldModel mapObjectModels[26];
extern GeometryTable* mapModelGeometry;
extern GeometryTable* mapObjectGeometry;
extern f32 mapObjectDrawDistances[3];
extern GplInstance** mapObjectInstances;
extern GplResource* mapObjectGpl;
extern VariantTable* mapObjectLodVariants;
extern OcclusionManager* gOcclusionManager;
Bounds lbl_802E9050;

bool IsVisibilityObjectVisible(const VisibilityObject*);
bool UpdateOcclusionFade(FieldItem*, const Mtx, CollisionRecord*);
void BeginEraseFade(FieldItem*);
void EndEraseFade(FieldItem*);
MtxPtr GetCameraView(Camera*);
s32 GetModelVariantId(VariantTable*, s32, s32);
void BeginShadowShader(s32);
void EndShadowShader();
bool HasVisibilityMap(OcclusionManager*);
void InitVisibilityObject(VisibilityObject*, const Bounds*);
bool AreBoundsInFrustum(OcclusionManager*, const Bounds*);
void ResetEraseFade(FieldItem*);
bool IsEraseFadeInactive(FieldItem*);

static inline CollisionRecord* FindCollision(const FieldGeometry* geometry) {
    if (!geometry || geometry->collision == 0xFFFF) {
        return NULL;
    }
    return gMapWorld->Collision(geometry->collision, 0);
}

void DrawFieldObject(const ObjectPoint* point, FieldItem* item) {
    if (!lbl_802E9038[item->condition]) {
        return;
    }
    if (!IsVisibilityObjectVisible(&item->visibility)) {
        return;
    }

    if (point->id >= 20000) {
        u32 index = point->id - 20000;
        mapObjectModels[index].model->Pose()->SetMatrix(point->transform);
        mapObjectModels[index].model->Update();
        CollisionRecord* collision = FindCollision(mapModelGeometry->Lookup(index));
        if (UpdateOcclusionFade(item, point->transform, collision)) {
            BeginEraseFade(item);
            mapObjectModels[index].model->Draw(GetCameraView(gCamera), 0);
            EndEraseFade(item);
        }
        return;
    }

    Vec position;
    position.x = point->transform[0][3];
    position.y = point->transform[1][3];
    position.z = point->transform[2][3];
    f32 depth = gCamera->Depth(&position);
    u32 index = GetModelVariantId(mapObjectLodVariants, point->id, depth >= mapObjectDrawDistances[0] ? 1 : 0);
    if (index == 249) {
        return;
    }
    CollisionRecord* collision = FindCollision(mapObjectGeometry->Lookup(index));
    if (UpdateOcclusionFade(item, point->transform, collision)) {
        GplInstance* object = mapObjectInstances[index];
        object->SetMatrix(point->transform);
        const FieldGeometry* geometry = mapObjectGeometry->Lookup(index);
        if (geometry && geometry->alpha) {
            BeginShadowShader(0);
            object->Draw(GetCameraView(gCamera), 0);
            EndShadowShader();
        } else {
            BeginEraseFade(item);
            object->Draw(GetCameraView(gCamera), 0);
            EndEraseFade(item);
        }
    }
}

static inline s32 Condition(u16 id) {
    switch (id) {
    case 20007:
        return 0;
    case 20008:
        return 1;
    case 144:
        return 2;
    case 25:
        return 3;
    case 217:
        return 4;
    case 90:
        return 5;
    case 267:
        return 6;
    case 141:
    case 283:
        return 7;
    case 142:
    case 284:
        return 8;
    case 266:
        return 9;
    default:
        return 10;
    }
}

struct FieldExtents {
    Vec min, max;
};

static inline Bounds* SectionBounds(u32 index) {
    const FieldExtents& data = Field<FieldExtents>(mapObjectGpl->Aux(index), 0);
    lbl_802E9050.Set(data.min.x, data.min.y, data.min.z, data.max.x, data.max.y, data.max.z);
    return &lbl_802E9050;
}

static inline Bounds* ModelBounds(u32 index) {
    const FieldGeometry* geometry = mapModelGeometry->Lookup(index);
    if (!geometry) {
        return NULL;
    }
    return SectionBounds(geometry->section);
}

void InitializeFieldObjectVisibility(void*, FieldTree* tree) {
    FieldCursor cursor;
    for (cursor.Begin(&tree->data->root); cursor.depth >= 0; cursor.Next()) {
        if (cursor.stack[cursor.depth].node->Leaf()) {
            ObjectNode* node = cursor.Current();
            u32 offset = cursor.Offset();
            const ObjectPoint* point;
            for (u32 i = 0; i < node->count; ++i) {
                point = &node->points[i];
                FieldItem* item = tree->Item(i + offset);
                item->condition = Condition(point->id);
                if (HasVisibilityMap(gOcclusionManager)) {
                    Bounds* bounds;
                    if (point->id >= 20000) {
                        bounds = ModelBounds(point->id - 20000);
                    } else {
                        bounds = SectionBounds(GetModelVariantId(mapObjectLodVariants, point->id, 0));
                    }
                    if (bounds) {
                        bounds->Transform(point->transform);
                        InitVisibilityObject(&item->visibility, bounds);
                    }
                }
            }
        }
    }
}

void DrawFieldObjectTree(void*, FieldTree* tree) {
    FieldCursor cursor;
    cursor.Begin(&tree->data->root);
    while (cursor.depth >= 0) {
        ObjectNode* node = cursor.Current();
        Bounds bounds(node->bounds[0].x, node->bounds[0].y, node->bounds[0].z, node->bounds[1].x,
                      node->bounds[1].y, node->bounds[1].z);
        if (!AreBoundsInFrustum(gOcclusionManager, &bounds)) {
            u32 i;
            u32 offset = cursor.offset;
            for (i = 0; i < node->count; ++i) {
                ResetEraseFade(&tree->items[i + offset]);
            }
            cursor.Skip();
            continue;
        }
        if (cursor.stack[cursor.depth].node->Leaf()) {
            u32 offset = cursor.offset;
            for (u32 i = 0; i < node->count; ++i) {
                DrawFieldObject(node->Point(i), &tree->items[i + offset]);
            }
        }
        cursor.Next();
    }
}

void DrawFieldObjectShadows(void*, FieldTree* tree) {
    u32 offset;
    FieldCursor cursor;
    cursor.Begin(&tree->data->root);
    while (cursor.depth >= 0) {
        ObjectNode* const node = cursor.Current();
        Bounds bounds(node->bounds[0].x, node->bounds[0].y, node->bounds[0].z, node->bounds[1].x,
                      node->bounds[1].y, node->bounds[1].z);
        if (!AreBoundsInFrustum(gOcclusionManager, &bounds)) {
            cursor.Skip();
            continue;
        }
        if (cursor.stack[cursor.depth].node->Leaf()) {
            offset = cursor.offset;
            for (u32 i = 0; i < node->count; ++i) {
                FieldItem* item = &tree->items[i + offset];
                if (IsEraseFadeInactive(item) || !lbl_802E9038[item->condition] ||
                    !IsVisibilityObjectVisible(&item->visibility)) {
                    continue;
                }
                u16 index;
                if (node->points[i].id >= 20000) {
                    const FieldGeometry* geometry =
                        mapModelGeometry->Lookup(node->points[i].id - 20000);
                    if (!geometry) {
                        continue;
                    }
                    index = geometry->shadow;
                } else {
                    const FieldGeometry* geometry = mapObjectGeometry->Lookup(node->points[i].id);
                    if (!geometry) {
                        continue;
                    }
                    index = geometry->shadow;
                }
                if (index != 0xFFFF) {
                    GplInstance* object = mapObjectInstances[index];
                    object->SetMatrix(node->points[i].transform);
                    object->Draw(GetCameraView(gCamera), 0);
                }
            }
        }
        cursor.Next();
    }
}
}
