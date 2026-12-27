#include "game/DisplayObject.h"
#include "game/FileManager.h"
#include "game/Directions.h"
#include "game/Memory.h"
#include "game/MapWorld.h"
#include "game/ObjectTree.h"
#include "game/Camera.h"
#include "game/Field.h"
#include "game/TaskCallbacks.inl"
#include "game/Wind.h"

#ifdef AWL_HOST
#include "game/SaveGame.h"
#include "sdk/field_objects.h"
extern "C" void ResetEraseFade(ObjectId*);
#else
struct VisibilityObject {
    VisibilityObject();
    ~VisibilityObject();

    Vec center;
    f32 radius, height;
    u32 cells[4];
    u32 count;
    f32 distance;
};

struct ObjectId;
extern "C" void ResetEraseFade(ObjectId*);

struct ObjectId {
    ObjectId() { ResetEraseFade(this); }
    virtual ~ObjectId() {}
    s32 id;
};
#endif

struct PlantInstance {
    ObjectId state;
    Vec scale;
    VisibilityObject visibility;
};

struct PlantModel : ObjectTree {
    explicit PlantModel(void* data);
    virtual ~PlantModel();
    PlantInstance* plants;
};

struct PlantSettings {
    u16 collision;
    u16 transform;
    bool animated;
    u8 field05[3];
};

struct PlantDefinition {
    u32 id;
    PlantSettings settings;
};

struct PlantGroup {
    MtxPtr* transforms;
    Vec* scales;
    u32 count;
    u32 capacity;
};

// The direction vectors precede the plant file names in this translation unit.
static Vec directions[4] = {axisNorth, axisSouth, axisWest, axisEast};

// Collision ID, transform mode and animation flag for each model.
static const u16 NoCollision = 0xFFFF;
extern const PlantDefinition plantDefinitions[] = {
    {60, {NoCollision, 1, true}},
    {61, {NoCollision, 1, true}},
    {62, {NoCollision, 1, true}},
    {63, {NoCollision, 1, true}},
    {64, {NoCollision, 1, true}},
    {65, {NoCollision, 1, true}},
    {66, {NoCollision, 1, true}},
    {67, {NoCollision, 1, true}},
    {68, {NoCollision, 1, true}},
    {69, {NoCollision, 1, true}},
    {92, {51, 1, true}},
    {95, {51, 1, true}},
    {96, {NoCollision, 2, true}},
    {97, {36, 1, true}},
    {99, {36, 1, true}},
    {101, {NoCollision, 2, true}},
    {102, {34, 1, true}},
    {104, {34, 1, true}},
    {106, {NoCollision, 2, true}},
    {107, {52, 1, true}},
    {109, {52, 1, true}},
    {111, {NoCollision, 2, true}},
    {205, {NoCollision, 1, true}},
    {206, {NoCollision, 1, true}},
    {261, {NoCollision, 2, true}},
    {262, {NoCollision, 2, true}},
    {263, {NoCollision, 2, true}},
    {264, {NoCollision, 2, true}},
    {194, {NoCollision, 1, true}},
    {196, {NoCollision, 1, true}},
    {197, {NoCollision, 0, false}},
    {202, {NoCollision, 0, false}},
    {203, {NoCollision, 0, false}},
    {204, {NoCollision, 0, false}},
};

struct PlantFile {
    void* buffer;
    u8 ready, decoded, useBlock, field07;

    explicit PlantFile(const char* name) : buffer(NULL), ready(0), useBlock(0) {
        buffer = gFiles->Load(name);
    }

    ~PlantFile() {
        if (buffer) {
            gFiles->Release(buffer);
            buffer = NULL;
        }
    }
};

struct PlantTableData {
    u32 count;
    const PlantDefinition* definitions;
    PlantGroup* groups;
    u32 size;
    u32* lookup;
};

struct PlantTable : PlantTableData {
    virtual ~PlantTable();

    PlantTable(const PlantDefinition* table, u32 length) {
        u32 i;
        definitions = table;
        count = length;
        size = 0;
        for (i = 0; i < count; ++i) {
            if (definitions[i].id > size) {
                size = definitions[i].id;
            }
        }
        ++size;
        lookup = new ("MapObject.h", 230) u32[size];
        for (u32 id = 0; id < size; ++id) {
            for (i = 0; i < count; ++i) {
                if (id == definitions[i].id) {
                    break;
                }
            }
            if (i >= count) {
                lookup[id] = -1;
            } else {
                lookup[id] = i;
            }
        }
        groups = new ("MapObject.h", 249) PlantGroup[count];
    }

    u32 Index(u32 id) const {
        if (id >= size) {
            return -1;
        }
        return lookup[id];
    }

    PlantGroup* Group(u32 id) {
        u32 index = Index(id);
        if (index == -1) {
            return NULL;
        }
        return &groups[index];
    }

    const PlantSettings* Settings(u32 id) const {
        u32 index = Index(id);
        if (index == -1) {
            return NULL;
        }
        return &definitions[index].settings;
    }
};

struct PlantGraphics : Task {
    PlantGraphics();
    virtual ~PlantGraphics();
    virtual s32 BeginUpdate(u32 events);
    virtual s32 Draw(u32 events);
    void Release();

    GplResource* resource;
    GplInstance** models;
    u32 count;
    void* variants;
    PlantModel* primary;
    PlantModel* secondary;
};

PlantTable* plantGraphicsTable;
PlantFile* secondaryPlantFile;

PlantGraphics::PlantGraphics() {}

PlantGraphics::~PlantGraphics() {
    Release();
}

void PlantGraphics::Release() {
    PlantGroup* group;
    delete primary;
    if (secondary) {
        delete secondary;
        secondary = NULL;
    }
    if (PlantFile* file = secondaryPlantFile) {
        delete file;
        secondaryPlantFile = NULL;
    }
    for (u32 i = 0; i < plantGraphicsTable->count; ++i) {
        group = &plantGraphicsTable->groups[i];
        delete[] group->transforms;
        group->transforms = NULL;
        delete[] group->scales;
        group->scales = NULL;
    }
    delete plantGraphicsTable;
}

// The leaf records index a flat array of instances. A skipped subtree advances
// the offset by its entire count, while normal traversal counts only leaves.
struct PlantCursor {
    struct Frame {
        ObjectNode* node;
        u32 branch;
    };

    s32 depth;
    u32 offset;
    Frame stack[16];

    PlantCursor() : depth(-1) {}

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

struct PlantBounds {
    Vec center;
    f32 radius, height, radiusXZ;

    PlantBounds() {}

    void Set(f32, f32, f32, f32, f32, f32);
    void Transform(const Mtx transform);
};

extern "C" {
#ifndef AWL_HOST
extern u8* gSaveGame;
#endif
s32 CountObjectTreePointsById(ObjectTreeData*, u16);
extern void* gOcclusionManager;
extern Mtx plantBillboardRotation;
extern const f32 plantDepths[3] = {60.0f, 100.0f, 1000.0f};
s32 GetModelVariantId(void*, u32, s32);
bool HasVisibilityMap(void*);
void InitVisibilityObject(VisibilityObject*, const PlantBounds*);
bool IsVisibilityObjectInFrustum(const VisibilityObject*);
bool AreBoundsInFrustum(void*, const PlantBounds*);
bool UpdateOcclusionFade(PlantInstance*, MtxPtr, CollisionRecord*);
bool IsEraseFadeInactive(void*);
u8* BeginEraseFade(ObjectId*);
void* EndEraseFade(void*);
MtxPtr GetCameraView(Camera*);

void PreparePlantInstances(PlantGraphics*, PlantModel*);

void InitializePlantGraphics(PlantGraphics* self, void* data, GplResource* resource, GplInstance** models,
                 u32 count, void* variants) {
    PlantGroup* group;
    self->resource = resource;
    self->models = models;
    self->count = count;
    self->variants = variants;
    self->primary = new ("ObjectPlantGraphics.cpp", 199) PlantModel(data);
    PreparePlantInstances(self, self->primary);
#ifdef AWL_HOST
    if (!gSaveGame->flag299AC) {
#else
    if (!gSaveGame[0x299AC]) {
#endif
        secondaryPlantFile = new ("ObjectPlantGraphics.cpp", 207) PlantFile("map-field3.oqt");
        self->secondary = new ("ObjectPlantGraphics.cpp", 208) PlantModel(secondaryPlantFile->buffer);
    } else {
        secondaryPlantFile = NULL;
        self->secondary = NULL;
    }
    plantGraphicsTable = new ("ObjectPlantGraphics.cpp", 227)
        PlantTable(plantDefinitions, sizeof(plantDefinitions) / sizeof(plantDefinitions[0]));
    for (u32 i = 0; i < plantGraphicsTable->count; ++i) {
        plantGraphicsTable->groups[i].capacity = 0;
    }
    for (u32 i = 0; i < self->count; ++i) {
        for (u32 j = 0; j < 2; ++j) {
            s32 id = GetModelVariantId(self->variants, i, j);
            if (id != 249) {
                PlantGroup* target = plantGraphicsTable->Group(id);
                if (target) {
                    target->capacity += CountObjectTreePointsById(self->primary->data, i);
                    if (self->secondary) {
                        target->capacity += CountObjectTreePointsById(self->secondary->data, i);
                    }
                }
            }
        }
    }
    for (u32 i = 0; i < plantGraphicsTable->count; ++i) {
        group = &plantGraphicsTable->groups[i];
        group->transforms = new ("ObjectPlantGraphics.cpp", 262) MtxPtr[group->capacity];
        group->scales = new ("ObjectPlantGraphics.cpp", 263) Vec[group->capacity];
    }
}

struct PlantExtents {
    Vec min, max;
};

static inline PlantBounds* ModelBounds(PlantGraphics* self, u32 id) {
    static PlantBounds bounds;
    const PlantExtents& limits = Field<PlantExtents>(self->resource->Aux(id), 0);
    bounds.Set(limits.min.x, limits.min.y, limits.min.z, limits.max.x, limits.max.y, limits.max.z);
    return &bounds;
}

static inline PlantInstance* InstanceAt(PlantModel* model, u32 idx) {
    return &model->plants[idx];
}

void PreparePlantInstances(PlantGraphics* self, PlantModel* model) {
    PlantInstance* plant;
    ObjectNode* node;
    ObjectPoint* point;
    u32 i;
    PlantCursor cursor;
    for (cursor.Begin(&model->data->root); cursor.depth >= 0; cursor.Next()) {
        if (cursor.stack[cursor.depth].node->Leaf()) {
            node = cursor.Current();
            for (i = 0; i < node->count; ++i) {
                point = &node->points[i];
                plant = InstanceAt(model, i + cursor.offset);
                Vec axis;
                axis.x = 1.0f;
                axis.y = 0.0f;
                axis.z = 0.0f;
                PSMTXMultVecSR(point->transform, &axis, &axis);
                plant->scale.x = PSVECMag(&axis);
                axis.x = 0.0f;
                axis.y = 1.0f;
                axis.z = 0.0f;
                PSMTXMultVecSR(point->transform, &axis, &axis);
                plant->scale.y = PSVECMag(&axis);
                axis.x = 0.0f;
                axis.y = 0.0f;
                axis.z = 1.0f;
                PSMTXMultVecSR(point->transform, &axis, &axis);
                plant->scale.z = PSVECMag(&axis);
                if (HasVisibilityMap(gOcclusionManager)) {
                    u32 id = GetModelVariantId(self->variants, point->id, 0);
                    PlantBounds* bounds = ModelBounds(self, id);
                    if (bounds) {
                        PlantBounds* world = bounds;
                        world->Transform(point->transform);
                        InitVisibilityObject(&plant->visibility, world);
                    }
                }
            }
        }
    }
}

void DrawPlantInstance(PlantGraphics* self, ObjectPoint* point, PlantInstance* plant) {
    if (!IsVisibilityObjectInFrustum(&plant->visibility)) {
        return;
    }
    MtxPtr matrix;
    GplInstance* model;
    Vec position;
    position.x = point->transform[0][3];
    position.y = point->transform[1][3];
    position.z = point->transform[2][3];
    f32 depth = gCamera->Depth(&position);
    u32 id = GetModelVariantId(self->variants, point->id, depth >= plantDepths[0] ? 1 : 0);
    if (id == 249) {
        return;
    }
    model = self->models[id];
    const PlantSettings* settings = plantGraphicsTable->Settings(id);
    CollisionRecord* collision;
    if (!settings) {
        collision = NULL;
    } else if (settings->collision == NoCollision) {
        collision = NULL;
    } else {
        collision = gMapWorld->Collision(settings->collision, 0);
    }
    if (!UpdateOcclusionFade(plant, point->transform, collision)) {
        return;
    }
    matrix = point->transform;
    if (IsEraseFadeInactive(plant) && settings->animated) {
        PlantGroup* group = plantGraphicsTable->Group(id);
        group->transforms[group->count] = matrix;
        Vec* scale = &group->scales[group->count];
        scale->x = plant->scale.x;
        scale->y = plant->scale.y;
        scale->z = plant->scale.z;
        ++group->count;
        return;
    }
    MtxPtr output = model->Matrix();
    switch (settings->transform) {
    case 2: {
        Mtx scaled;
        PSMTXScale(scaled, plant->scale.x, plant->scale.y, plant->scale.z);
        PSMTXConcat(plantBillboardRotation, scaled, scaled);
        PSMTXTransApply(scaled, scaled, matrix[0][3], matrix[1][3], matrix[2][3]);
        ApplyPlantWindTransform(Wind::Manager::Instance(), scaled, output);
        break;
    }
    case 1:
        ApplyPlantWindTransform(Wind::Manager::Instance(), matrix, output);
        break;
    case 0:
        PSMTXCopy(matrix, output);
        break;
    }
    if (settings->animated) {
        BeginEraseFade(&plant->state);
    }
    model->Draw(GetCameraView(gCamera), 0);
    if (settings->animated) {
        EndEraseFade(plant);
    }
}

void DrawPlantTree(PlantGraphics* self, PlantModel* model) {
    PlantCursor cursor;
    u32 start;
    u32 j;
    cursor.Begin(&model->data->root);
    while (cursor.depth >= 0) {
        ObjectNode* node = cursor.Current();
        PlantBounds bounds;
        bounds.Set(node->bounds[0].x, node->bounds[0].y, node->bounds[0].z, node->bounds[1].x,
                   node->bounds[1].y, node->bounds[1].z);
        if (!AreBoundsInFrustum(gOcclusionManager, &bounds)) {
            start = cursor.offset;
            for (u32 i = 0; i < node->count; ++i) {
                ResetEraseFade(&model->plants[i + start].state);
            }
            cursor.Skip();
        } else {
            if (cursor.stack[cursor.depth].node->Leaf()) {
                start = cursor.offset;
                for (j = 0; j < node->count; ++j) {
                    DrawPlantInstance(self, &node->points[j], &model->plants[j + start]);
                }
            }
            cursor.Next();
        }
    }
}
}

inline ObjectTree::~ObjectTree() {}

PlantModel::PlantModel(void* source) : ObjectTree(source) {
    plants = new ("QuadTree.h", 333) PlantInstance[data->root.count];
}

PlantModel::~PlantModel() {
    delete[] plants;
}

PlantTable::~PlantTable() {
    delete[] lookup;
    delete[] groups;
}
