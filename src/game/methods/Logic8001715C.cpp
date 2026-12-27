#include "dolphin/gx/GXStruct.h"
#include "dolphin/gx/GXPixel.h"
#include "dolphin/gx/GXTev.h"
#include "game/ActorModel.h"
#include "game/DayTimer.h"
#include "game/Directions.h"
#include "game/Field.h"
#include "game/FieldActor.h"
#include "game/FileManager.h"
#include "game/FrameEvents.h"
#include "game/Geometry.h"
#include "game/MapListener.h"
#include "game/MapObject.h"
#include "game/MapObjects.h"
#include "game/MapWorld.h"
#include "game/Memory.h"
#include "game/ObjectTree.h"
#ifdef AWL_HOST
#include "game/RuntimeState.h"
#include "game/MapCondition.h"
#include "game/SaveGame.h"
#endif

struct FieldFile {
    void* buffer;
    u8 ready;
    u8 decoded;
    u8 useBlock;
    u8 field07;

    void* Buffer() const { return buffer; }

    explicit FieldFile(const char* name) : buffer(NULL), ready(0), useBlock(0) {
        buffer = gFiles->Load(name);
    }

    ~FieldFile() {
        if (buffer) {
            gFiles->Release(buffer);
            buffer = NULL;
        }
    }
};

inline ObjectTree::~ObjectTree() {}
#include "game/MapObject.inl"

#ifndef AWL_HOST
struct InteractionTask : InteractableActor, Task {
    s32 item;
    s32 state;

    InteractionTask(s32 id, s32 item, Vec* point, const Vec* facing, f32 radius, f32 angle);
    ~InteractionTask();
    virtual s32 BeginUpdate(u32);
    virtual s32 Tick(u32);
    virtual s32 EndUpdate(u32);
    virtual s32 Receive(ItemMessage*);
    virtual void GetTarget(TargetId*);
};
#endif

// The map and both render passes share the task link callbacks.
inline void DrawTask::Unlink() {
    Detach();
}

inline void UpdateTask::Unlink() {
    Detach();
}

inline void ScheduledTask::Unlink() {
    Detach();
}

struct DoorList {
    ObjectTreeData* tree;
    u32 count;

    DoorList() : tree(NULL), count(0) {}
};

struct FieldGeometry {
    u16 shadow;
    u16 collision;
    u8 obstacle;
    u8 section;
    u16 alpha;
};

struct GeometryRow {
    u32 id;
    FieldGeometry geometry;
};

struct TriggerSetting {
    s32 type;
    s32 field04;
    s32 target;
    Vec position;
    Vec direction;
    f32 radius;
    f32 angle;
};

struct ChapterFiles {
    const char* houses;
    const char* plants;
    const char* other;
    const char* particles;
    const char* obstacles;
    const char* billboards;
    const char* doors;
};

// Four direction vectors and three draw distances precede the trigger records.
static Vec mapNorth = axisNorth;
static Vec mapSouth = axisSouth;
static Vec mapWest = axisWest;
static Vec mapEast = axisEast;
#ifdef AWL_HOST
__attribute__((used)) // The original linker exports this pool entry as mapObjectDrawDistances.
#endif
static f32 drawDistances[3] = {60.0f, 100.0f, 1000.0f};

static TriggerSetting triggerSettings[] = {
    {18, -1, 423, {178.56f, 13.0f, 144.44f}, {1.0f, 0.0f, 0.05f}, 2.97f, 1.69f},
    {18, -1, 422, {193.83f, 12.9f, 134.69f}, {0.02f, 0.0f, -0.99f}, 3.29f, 3.14f},
    {18, -1, 424, {216.94f, 26.01f, 46.94f}, {0.96f, 0.0f, -0.25f}, 5.0f, 3.14f},
    {18, -1, 425, {114.03f, 6.0f, 44.82f}, axisSouth, 1.96f, 1.15f},
    {18, -1, 425, {113.29f, 6.0f, 53.0f}, axisNorth, 1.96f, 1.15f},
    {18, -1, 426, {79.05f, 1.63f, 55.35f}, {0.02f, 0.0f, -0.99f}, 2.45f, 3.13f},
    {18, -1, 430, {143.33f, 10.5f, 77.76f}, {0.98f, 0.0f, 0.0f}, 2.5f, 3.12f},
    {18, -1, 431, {138.97f, 9.45f, 89.83f}, {0.0f, 0.0f, 1.0f}, 2.81f, 1.69f},
    {18, -1, 435, {132.73f, 7.82f, 120.35f}, {0.79f, 0.0f, 0.61f}, 2.11f, 1.22f},
    {18, -1, 436, {134.12f, 7.98f, 125.56f}, {-0.37f, 0.0f, -0.92f}, 1.2f, 1.79f},
    {18, -1, 439, {57.82f, 0.0f, 142.42f}, {0.23f, 0.0f, -0.97f}, 3.0f, 2.95f},
    {18, -1, 439, {56.32f, 0.0f, 145.87f}, {-0.99f, 0.0f, 0.07f}, 2.83f, 1.57f},
    {18, -1, 438, {50.06f, 0.18f, 110.71f}, {0.06f, 0.0f, 0.99f}, 3.0f, 3.14f},
    {18, -1, 429, {114.46f, 6.79f, 97.03f}, axisNorth, 3.14f, 2.05f},
    {18, -1, 429, {108.09f, 6.79f, 93.86f}, {0.91f, 0.0f, -0.4f}, 3.0f, 1.05f},
    {18, -1, 427, {119.53f, 6.79f, 92.94f}, {-0.95f, 0.0f, -0.29f}, 2.5f, 1.63f},
    {18, -1, 434, {162.91f, 11.47f, 213.9f}, {-0.3f, 0.0f, 0.95f}, 2.07f, 3.13f},
    {18, -1, 432, {115.85f, 6.5f, 216.03f}, {-0.87f, 0.0f, -0.48f}, 1.66f, 3.14f},
    {18, -1, 440, {138.17f, 9.0f, 177.0f}, axisSouth, 1.89f, 2.76f},
    {18, -1, 428, {117.96f, 6.79f, 87.62f}, {-0.51f, 0.0f, 0.85f}, 3.1f, 1.17f},
    {18, -1, 428, {119.96f, 6.79f, 87.8f}, {-0.76f, 0.0f, 0.64f}, 3.0f, 0.49f},
    {18, -1, 428, {121.36f, 6.79f, 89.61f}, {-0.73f, 0.0f, 0.67f}, 3.0f, 0.44f},
    {18, -1, 433, {167.79f, 11.72f, 216.57f}, {-1.0f, 0.0f, 0.0f}, 2.58f, 0.49f},
    {18, -1, 433, {167.66f, 11.79f, 222.46f}, {-1.0f, 0.0f, 0.0f}, 2.51f, 0.5f},
    {18, -1, 421, {166.14f, 12.5f, 118.22f}, {0.0f, 0.0f, 1.0f}, 2.57f, 0.67f},
    {-1},
};

static const u32 objectFlags[] = {
    3, 2, 7, 3, 1, 2, 2, 3, 3, 2, 2, 2, 3, 3, 2, 3, 3, 7, 7, 1, 0, 0, 0,
};

static const char* const skeletonNames[] = {
    "mapobj--0.act", "mapobj--1.act", "mapobj--21.act", "mapobj--3.act",
    "mapobj--4.act", "mapobj--23.act", "mapobj--6.act", "mapobj--24.act",
    "mapobj--22.act", "mapobj--7.act", "mapobj--8.act", "mapobj--9.act",
    "mapobj--10.act", "mapobj--11.act", "mapobj--12.act", "mapobj--13.act",
    "mapobj--14.act", "mapobj--15.act", "mapobj--16.act", "mapobj--17.act",
    "mapobj--18.act", "mapobj--19.act", "mapobj--20.act", "mapobj--25.act",
    "mapobj--26.act", "mapobj--27.act",
};

static ChapterFiles chapters[] = {
    {"map1-p-house.oqt", "map1-p-plant.oqt", "map1-p-other.oqt",
     "map1-p-ptcl.oqt", "map1-p-obst.oqt", "map1-p-obstBB.oqt", "map1-doorcol.oqt"},
    {"map2-p-house.oqt", "map2-p-plant.oqt", "map2-p-other.oqt",
     "map2-p-ptcl.oqt", "map2-p-obst.oqt", "map2-p-obstBB.oqt", "map2-doorcol.oqt"},
    {"map3-p-house.oqt", "map3-p-plant.oqt", "map3-p-other.oqt",
     "map3-p-ptcl.oqt", "map3-p-obst.oqt", "map3-p-obstBB.oqt", "map3-doorcol.oqt"},
    {"map4-p-house.oqt", "map4-p-plant.oqt", "map4-p-other.oqt",
     "map4-p-ptcl.oqt", "map4-p-obst.oqt", "map4-p-obstBB.oqt", "map4-doorcol.oqt"},
    {"map5-p-house.oqt", "map5-p-plant.oqt", "map5-p-other.oqt",
     "map5-p-ptcl.oqt", "map5-p-obst.oqt", "map5-p-obstBB.oqt", "map5-doorcol.oqt"},
    {"map5-p-house.oqt", "map5-p-plant.oqt", "map5-p-other.oqt",
     "map5-p-ptcl.oqt", "map5-p-obst.oqt", "map5-p-obstBB.oqt", "map5-doorcol.oqt"},
};

static const GeometryRow objectGeometry[] = {
    {11, {224, 3, 0, 0, 0}},
    {51, {243, 6, 0, 0, 0}},
    {55, {245, 7, 0, 0, 0}},
    {58, {247, 8, 0, 0, 0}},
    {59, {248, 9, 0, 0, 0}},
    {251, {258, 10, 0, 0, 0}},
    {253, {259, 11, 0, 0, 0}},
    {199, {0xFFFF, 38, 0, 0, 0}},
    {151, {0xFFFF, 39, 0, 0, 0}},
    {252, {0xFFFF, 40, 0, 0, 0}},
    {35, {0xFFFF, 41, 0, 0, 0}},
    {148, {0xFFFF, 42, 0, 0, 0}},
    {279, {0xFFFF, 43, 0, 0, 0}},
    {278, {0xFFFF, 44, 0, 0, 0}},
    {149, {0xFFFF, 45, 0, 0, 0}},
    {281, {0xFFFF, 46, 0, 0, 0}},
    {145, {0xFFFF, 47, 0, 0, 0}},
    {283, {0xFFFF, 48, 0, 0, 0}},
    {284, {0xFFFF, 0xFFFF, 0, 0, 1}},
    {93, {0xFFFF, 51, 1, 0, 0}},
    {94, {0xFFFF, 51, 1, 0, 0}},
    {98, {0xFFFF, 36, 1, 0, 0}},
    {100, {0xFFFF, 36, 1, 0, 0}},
    {103, {0xFFFF, 34, 1, 0, 0}},
    {105, {0xFFFF, 34, 1, 0, 0}},
    {108, {0xFFFF, 52, 1, 0, 0}},
    {110, {0xFFFF, 52, 1, 0, 0}},
};

static const GeometryRow modelGeometry[] = {
    {0, {218, 12, 0, 0, 0}},
    {1, {222, 13, 0, 5, 0}},
    {2, {223, 14, 0, 7, 0}},
    {3, {225, 15, 0, 12, 0}},
    {4, {226, 16, 0, 14, 0}},
    {5, {227, 17, 0, 16, 0}},
    {6, {228, 18, 0, 18, 0}},
    {7, {229, 19, 0, 20, 0}},
    {8, {230, 20, 0, 22, 0}},
    {9, {232, 21, 0, 26, 0}},
    {10, {233, 22, 0, 28, 0}},
    {11, {234, 23, 0, 30, 0}},
    {12, {235, 24, 0, 32, 0}},
    {13, {236, 25, 0, 36, 0}},
    {14, {237, 26, 0, 38, 0}},
    {15, {238, 27, 0, 40, 0}},
    {16, {239, 28, 0, 42, 0}},
    {17, {240, 29, 0, 45, 0}},
    {18, {241, 30, 0, 47, 0}},
    {19, {242, 49, 0, 49, 0}},
    {20, {244, 32, 0, 53, 0}},
    {21, {246, 50, 0, 56, 0}},
    {23, {219, 0, 0, 2, 0}},
    {24, {220, 1, 0, 3, 0}},
    {25, {221, 2, 0, 4, 0}},
};

template <u32 N> struct GeometryTable {
    u32 count;
    const GeometryRow* rows;
    u8* flags;
    u32 idCount;
    u32* indices;

    explicit GeometryTable(const GeometryRow* data) {
        u32 i;
        rows = data;
        count = N;
        idCount = 0;
        for (i = 0; i < count; ++i) {
            if (rows[i].id > idCount) {
                idCount = rows[i].id;
            }
        }
        ++idCount;
        indices = new ("MapObject.h", 230) u32[idCount];
        for (u32 id = 0; id < idCount; ++id) {
            for (i = 0; i < count; ++i) {
                if (id == rows[i].id) {
                    break;
                }
            }
            if (i >= count) {
                indices[id] = -1;
            } else {
                indices[id] = i;
            }
        }
        flags = new ("MapObject.h", 249) u8[count];
    }

    virtual ~GeometryTable() {
        delete[] indices;
        delete[] flags;
    }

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

struct MapMotion;
extern MapMotion* gMapMotion;

struct MapMotion : Singleton<MapMotion, &gMapMotion> {
    MapMotion();
    virtual ~MapMotion();
};

struct PlantModel;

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

#include "game/MapWater.h"

struct MapTree;
struct TexturePalette;

struct MapLamp : Task {
    MapLamp();
    virtual ~MapLamp();
    virtual s32 BeginUpdate(u32);
    virtual s32 Draw(u32);
#ifndef AWL_HOST
    virtual void Reset();
#endif
    MapTree* tree;
    GplResource* resource;
    TexturePalette* palette;
    u8 lit;
};

struct ParticleTree;

struct MapParticle : Task {
    MapParticle();
    virtual ~MapParticle();
    virtual s32 BeginUpdate(u32 events);
    virtual s32 Draw(u32 events);
    virtual s32 LateUpdate(u32 events);

    s32 bank;
    ParticleTree* tree;
    u32 mask;
};

struct OcclusionManager;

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
#ifdef AWL_HOST
bool EvaluateMapObjectCondition(u32 condition) {
    switch (condition) {
    case 0: return gSaveGame->facility1;
    case 1: return gSaveGame->facility2;
    case 2: return gSaveGame->flag299A8;
    case 3: return gSaveGame->flag299A9;
    case 4: return !gSaveGame->facility2;
    case 5: return gSaveGame->calfAreaActive && !gSaveGame->calfFeedPending;
    case 6: return gSaveGame->calfAreaActive && gSaveGame->calfFeedPending;
    case 7: return gRuntimeState->field3F3;
    case 8: return AwlFishingActive();
    case 9: return gSaveGame->petFoodAvailable;
    default: return true;
    }
}
#else
extern void* gSaveGame;
extern void* gRuntimeState;

bool EvaluateMapObjectCondition(u32 condition) {
    const void* const save = gSaveGame;
    const void* const state = gRuntimeState;
    switch (condition) {
    case 0:
        return Field<bool>(save, 0x299A5);
    case 1:
        return Field<bool>(save, 0x299A6);
    case 2:
        return Field<bool>(save, 0x299A8);
    case 3:
        return Field<bool>(save, 0x299A9);
    case 4:
        return !Field<bool>(save, 0x299A6);
    case 5:
        return Field<bool>(save, 0x299AF) && !Field<bool>(save, 0x299B0);
    case 6:
        return Field<bool>(save, 0x299AF) && Field<bool>(save, 0x299B0);
    case 7:
        return Field<bool>(state, 0x3F3);
    case 8:
        return Field<bool>(state, 0x3F1);
    case 9:
        return Field<bool>(save, 0x299AA);
    case 10:
    default:
        return true;
    }
}
#endif

GplResource* mapObjectGpl;
GplInstance** mapObjectInstances;
void* mapObjectLodVariants;
FieldModel mapObjectModels[26];
FieldFile* lbl_8034902C;
FieldFile* lbl_80349030;
FieldFile* lbl_80349034;
FieldFile* lbl_80349038;
FieldFile* lbl_8034903C;
FieldFile* lbl_80349040;
FieldFile* lbl_80349044;
FieldFile* lbl_80349048;
PlantGraphics* mapPlantGraphics;
MapWater* mapWaterTask;
MapLamp* mapLampTask;
MapMotion* mapObjectMotion;
MapParticle* mapParticleTask;
GeometryTable<27>* mapObjectGeometry;
GeometryTable<25>* mapModelGeometry;

void LoadMapDoorTree(DoorList*, const char* path);
u32 CreateMapDoorActors(DoorList*, DoorActor**);
void ReleaseMapDoorTree(DoorList*);
void AppendInteractableActor(IntrusiveList<InteractableActor>*, ListNode<InteractableActor>*);
void BindMapMotionObjects(MapMotion*, MapObjects*);
void InitializePlantGraphics(PlantGraphics*, void*, GplResource*, GplInstance**, u32, void*);
void InitializeMapLamps(MapLamp*, void*, GplResource*);
void LoadMapParticles(MapParticle*, const char*, GplResource*);
void InitializeFieldObjectVisibility(MapObjects*, CollisionTree*);

void OpenEnvironmentMapObjects(MapObjects* self, void* owner) {
    u32 chapter = gClock->Chapter();
    self->owner = owner;

    lbl_8034902C = new ("MapObject.cpp", 675) FieldFile(chapters[chapter].houses);
    lbl_80349030 = new ("MapObject.cpp", 676) FieldFile(chapters[chapter].other);
    lbl_80349034 = new ("MapObject.cpp", 677) FieldFile(chapters[chapter].obstacles);
    lbl_80349038 = new ("MapObject.cpp", 678) FieldFile(chapters[chapter].billboards);

    self->trees[0] = new ("MapObject.cpp", 680) CollisionTree(lbl_8034902C->buffer);
    self->trees[1] = new ("MapObject.cpp", 681) CollisionTree(lbl_80349030->buffer);
    self->objectsPass.tree = new ("MapObject.cpp", 683) ObjectTree(lbl_80349034->buffer);
    self->lightsPass.tree = new ("MapObject.cpp", 685) ObjectTree(lbl_80349038->buffer);

    DoorList doors;
    LoadMapDoorTree(&doors, chapters[chapter].doors);
#ifdef AWL_HOST
    DoorActor** actors = new ("MapObject.cpp", 690) DoorActor*[doors.tree->root.count];
#else
    DoorActor* actors[32];
#endif
    u32 count = CreateMapDoorActors(&doors, actors);
    ReleaseMapDoorTree(&doors);
    for (u32 i = 0; i < count; ++i) {
        AppendInteractableActor(&self->doors, actors[i]);
        gTasks->Register(actors[i], 0xD000);
    }
#ifdef AWL_HOST
    delete[] actors;
#endif

    mapObjectMotion = new ("MapObject.cpp", 704) MapMotion;
    BindMapMotionObjects(mapObjectMotion, self);
    LoadGpl(&mapObjectGpl, "mapobj.gpl");
    mapObjectInstances = new ("MapObject.cpp", 711) GplInstance*[mapObjectGpl->Count()];
    for (u16 i = 0; i < mapObjectGpl->Count(); ++i) {
        CreateDisplayObject(&mapObjectInstances[i], mapObjectGpl, i, NULL);
    }

    lbl_80349048 = new ("MapObject.cpp", 720) FieldFile("mapobj.lod");
    mapObjectLodVariants = lbl_80349048->buffer;
    Mtx identity;
    PSMTXIdentity(identity);
    for (s32 i = 0; i < 26; ++i) {
        if (!gFiles->Exists(skeletonNames[i])) {
            mapObjectModels[i].model = NULL;
            mapObjectModels[i].skeleton = NULL;
            continue;
        }
        LoadSkeleton(&mapObjectModels[i].skeleton, skeletonNames[i]);
        CreateModel(&mapObjectModels[i].model, mapObjectModels[i].skeleton, mapObjectGpl, NULL);
        mapObjectModels[i].model->Pose()->SetMatrix(identity);
    }

    lbl_80349040 = new ("MapObject.cpp", 745) FieldFile(chapters[chapter].plants);
    mapPlantGraphics = new ("MapObject.cpp", 746) PlantGraphics;
    void* plants = lbl_80349040->Buffer();
    InitializePlantGraphics(mapPlantGraphics, plants, mapObjectGpl, mapObjectInstances, mapObjectGpl->Count(), mapObjectLodVariants);

    lbl_8034903C = new ("MapObject.cpp", 756) FieldFile("mapwater.oqt");
    mapWaterTask = new ("MapObject.cpp", 757) MapWater;
    mapWaterTask->Load(static_cast<ObjectTreeData*>(lbl_8034903C->buffer), mapObjectGpl);
    lbl_80349044 = new ("MapObject.cpp", 763) FieldFile("maplamp.oqt");
    mapLampTask = new ("MapObject.cpp", 764) MapLamp;
    InitializeMapLamps(mapLampTask, lbl_80349044->buffer, mapObjectGpl);
    mapParticleTask = new ("MapObject.cpp", 770) MapParticle;
    LoadMapParticles(mapParticleTask, chapters[chapter].particles, mapObjectGpl);

    mapObjectGeometry = new ("MapObject.cpp", 777) GeometryTable<27>(objectGeometry);
    mapModelGeometry = new ("MapObject.cpp", 778) GeometryTable<25>(modelGeometry);

    InitializeFieldObjectVisibility(self, self->trees[0]);
    InitializeFieldObjectVisibility(self, self->trees[1]);
    if (gMapWorld->Ready(10)) {
        CollisionTree* tree = self->trees[1];
        FieldCursor cursor;
        for (cursor.Begin(&tree->data->root); cursor.depth >= 0; cursor.Next()) {
            ObjectNode* node = cursor.Current();
            if (cursor.stack[cursor.depth].node->Leaf()) {
                for (u32 i = 0; i < node->count; ++i) {
                    const ObjectPoint* point = &node->points[i];
                    if (point->id >= 20000) {
                        continue;
                    }
                    const FieldGeometry* geometry = mapObjectGeometry->Lookup(point->id);
                    if (!geometry || !geometry->obstacle) {
                        continue;
                    }
                    Vec position;
                    PSMTXMultVec(point->transform, &origin, &position);
                    if (!gMapWorld->OnGround(&position)) {
                        continue;
                    }
                    MapObject* object = &tree->objects[i + cursor.offset].object;
                    object->enabled = true;
                    object->SetRadius(0.6f);
                    object->kind = 1;
                    object->transformed = false;
                    object->position.x = position.x;
                    object->position.y = position.y;
                    object->position.z = position.z;
                    object->Attach();
                }
            }
        }
    }

    self->Open();
    TriggerSetting* trigger;
    s32 id;

    TaskManager* tasks = TaskManager::Instance();
    trigger = triggerSettings;
    for (id = 211; trigger->type != -1; ++trigger, ++id) {
        InteractionTask* actor = new ("MapObject.cpp", 856) InteractionTask(
            id, trigger->target, &trigger->position, &trigger->direction, trigger->radius,
            trigger->angle);
        AppendInteractableActor(&self->triggers, actor);
        tasks->Register(actor, 0xD000);
    }
}

void DeleteAnimalActors(IntrusiveList<InteractableActor>*);

void CloseEnvironmentMapObjects(MapObjects* self) {
    for (s32 i = 0; i < 26; ++i) {
        ReleaseModel(&mapObjectModels[i].model);
        CloseSkeleton(&mapObjectModels[i].skeleton);
        mapObjectModels[i].model = NULL;
        mapObjectModels[i].skeleton = NULL;
    }
    self->Close();

    for (u32 i = 0; i < mapObjectGpl->Count(); ++i) {
        ReleaseDisplayObject(&mapObjectInstances[i]);
        mapObjectInstances[i] = NULL;
    }
    delete[] mapObjectInstances;
    mapObjectInstances = NULL;
    CloseGpl(&mapObjectGpl);
    mapObjectGpl = NULL;

    DeleteAnimalActors(&self->doors);
    delete self->lightsPass.tree;
    delete self->objectsPass.tree;
    delete self->trees[1];
    delete self->trees[0];
    delete mapPlantGraphics;
    mapPlantGraphics = NULL;
    delete mapWaterTask;
    mapWaterTask = NULL;
    delete mapLampTask;
    mapLampTask = NULL;
    delete mapObjectGeometry;
    mapObjectGeometry = NULL;
    delete mapModelGeometry;
    mapModelGeometry = NULL;
    delete mapObjectMotion;
    mapObjectMotion = NULL;
    delete mapParticleTask;
    mapParticleTask = NULL;

    delete lbl_8034902C;
    delete lbl_80349030;
    delete lbl_80349034;
    delete lbl_80349038;
    delete lbl_80349040;
    delete lbl_8034903C;
    delete lbl_80349044;
    delete lbl_80349048;
    DeleteAnimalActors(&self->triggers);
}
}

CollisionTree::CollisionTree(void* source) : ObjectTree(source) {
    objects = new ("QuadTree.h", 333) CollisionItem[data->root.count];
}

CollisionItem::~CollisionItem() {}
CollisionItem::CollisionItem() {}

extern "C" {
u8 lbl_802E9038[11];

void RefreshMapObjectConditions() {
    for (u32 i = 0; i < 11; ++i) {
        lbl_802E9038[i] = EvaluateMapObjectCondition(i);
    }
}

extern void* gShadowManager;
u32 GetEnvironmentShadeColor(DayTimer*);
#ifdef AWL_HOST
void SetMapWaterColor(MapWater*, GXColor);
TexturePalette* GetMapObjectPalette();
void SetMapLampPalette(MapLamp*, TexturePalette*);
void ApplyMapLampMaterials(MapLamp*);
#else
void SetMapWaterColor(MapWater*, const GXColor&);
#endif
bool IsShadowManagerInitialized(void*);
void UpdateMapObjectMotions(MapMotion*);
}

#ifdef AWL_HOST
void MapObjects::Open() {
    palette = GetMapObjectPalette();
    mapObjectGpl->Bind(palette);
    SetMapLampPalette(mapLampTask, palette);
    ApplyMapLampMaterials(mapLampTask);
}

void MapObjects::Close() {
    palette = NULL;
}
#endif

s32 MapObjects::BeginUpdate(u32) {
    gTasks->UpdateQueue::Register(this, 0x1000);
    mapWaterTask->BeginUpdate(0);
    mapParticleTask->BeginUpdate(0);
    mapPlantGraphics->BeginUpdate(0);
    mapLampTask->BeginUpdate(0);
    UpdateMapObjectMotions(mapObjectMotion);
    return 0;
}

s32 MapObjects::LateUpdate(u32) {
    RefreshMapObjectConditions();

    union {
        u32 packed;
        GXColor value;
    } color;

    color.packed = GetEnvironmentShadeColor(gDayTimer);
    SetMapWaterColor(mapWaterTask, color.value);
    gTasks->DrawQueue::Register(this, 0x2004);
    if (IsShadowManagerInitialized(gShadowManager)) {
        gTasks->DrawQueue::Register(&objectsPass, 0x41);
        gTasks->DrawQueue::Register(&lightsPass, 0x51);
    }
    return 0;
}

extern "C" {
ActorModel* GetChapterMapObjectModel(void*, u32 index) {
    if (index == 0) {
        switch (s32(gClock->Chapter())) {
        case 0:
            break;
        case 1:
            index = 23;
            break;
        case 2:
            index = 24;
            break;
        case 3:
        case 4:
        case 5:
            index = 25;
            break;
        }
    }
    return mapObjectModels[index].model;
}

extern OcclusionManager* gOcclusionManager;
void PSMTXTrans(Mtx out, f32 x, f32 y, f32 z);
bool IsSphereInShadowView(OcclusionManager*, const Vec*, f32);
void DrawMapObstacle(MapMainPass*, const ObjectPoint*);
MtxPtr GetShadowLightViewMatrix();
MtxPtr GetShadowRotationMatrix();
bool ShouldDrawMapObstacle(u32 id);

void DrawMapObstacleTree(MapMainPass* self, ObjectTree* tree) {
    FieldCursor cursor;
    cursor.Begin(&tree->data->root);
    while (cursor.depth >= 0) {
        ObjectNode* node = cursor.Current();
        Bounds bounds(node->bounds[0].x, node->bounds[0].y, node->bounds[0].z,
                      node->bounds[1].x, node->bounds[1].y, node->bounds[1].z);
        if (!IsSphereInShadowView(gOcclusionManager, &bounds.center, bounds.radius)) {
            cursor.Skip();
            continue;
        }
        if (cursor.stack[cursor.depth].node->Leaf()) {
            for (u32 i = 0; i < node->count; ++i) {
                DrawMapObstacle(self, node->Point(i));
            }
        }
        cursor.Next();
    }
}

void DrawMapBillboardTree(MapOverlayPass*, ObjectTree* tree) {
    GplInstance* object;
    FieldCursor cursor;
    cursor.Begin(&tree->data->root);
    while (cursor.depth >= 0) {
        ObjectNode* node = cursor.Current();
        Bounds bounds(node->bounds[0].x, node->bounds[0].y, node->bounds[0].z,
                      node->bounds[1].x, node->bounds[1].y, node->bounds[1].z);
        if (!IsSphereInShadowView(gOcclusionManager, &bounds.center, bounds.radius)) {
            cursor.Skip();
            continue;
        }
        if (cursor.stack[cursor.depth].node->Leaf()) {
            for (u32 i = 0; i < node->count; ++i) {
                object = mapObjectInstances[node->points[i].id];
                Mtx translation;
                PSMTXTrans(translation, node->points[i].transform[0][3],
                           node->points[i].transform[1][3], node->points[i].transform[2][3]);
                PSMTXConcat(translation, GetShadowRotationMatrix(), object->Matrix());
                object->Draw(GetShadowLightViewMatrix(), 0);
            }
        }
        cursor.Next();
    }
}

void DrawMapObstacle(MapMainPass*, const ObjectPoint* point) {
    if (!ShouldDrawMapObstacle(point->id)) {
        return;
    }
    if (point->id >= 20000) {
        u32 index = point->id - 20000;
        mapObjectModels[index].model->Pose()->SetMatrix(point->transform);
        mapObjectModels[index].model->Update();
        mapObjectModels[index].model->Draw(GetShadowLightViewMatrix(), 0);
    } else {
        GplInstance* object = mapObjectInstances[point->id];
        object->SetMatrix(point->transform);
        object->Draw(GetShadowLightViewMatrix(), 0);
    }
}

bool ShouldDrawMapObstacle(u32 id) {
#ifdef AWL_HOST
    switch (id) {
    case 171: return EvaluateMapObjectCondition(0);
    case 172: return EvaluateMapObjectCondition(1);
    case 173: return EvaluateMapObjectCondition(3);
    case 283: return EvaluateMapObjectCondition(7);
    default: return true;
    }
#else
    if (id == 171 && !Field<bool>(gSaveGame, 0x299A5)) {
        return false;
    }
    if (id == 172 && !Field<bool>(gSaveGame, 0x299A6)) {
        return false;
    }
    if (id == 173 && !Field<bool>(gSaveGame, 0x299A9)) {
        return false;
    }
    if (id == 283 && !Field<bool>(gRuntimeState, 0x3F3)) {
        return false;
    }
    return true;
#endif
}
}

s32 MapMainPass::Draw(u32) {
    DrawMapObstacleTree(this, tree);
    return 0;
}

s32 MapOverlayPass::Draw(u32) {
    DrawMapBillboardTree(this, tree);
    return 0;
}

struct ColorPassBase {
    virtual ~ColorPassBase() {}
    virtual void Begin() { Apply(); }
    virtual void End() { Reset(); }
    virtual void Apply() = 0;
    virtual void Reset() = 0;
};

struct ColorPass : ColorPassBase {
    virtual ~ColorPass();
    virtual void Apply();
    virtual void Reset();
    GXColor color;
};

CollisionTree* lbl_80349068;
CollisionTree* lbl_8034906C;
ColorPass lbl_80349070;

extern "C" {
void* SetSolidPassColor(ColorPass*, const GXColor*);
void DrawFieldObjectShadows(MapObjects*, CollisionTree*);
void DrawFieldObjectTree(MapObjects*, CollisionTree*);
}

s32 MapObjects::Draw(u32) {
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
    GXSetZMode(GX_FALSE, GX_LEQUAL, GX_FALSE);

    GXColor color = {0, 0, 0, 128};
    SetSolidPassColor(&lbl_80349070, &color);
    lbl_80349070.Begin();
    DrawFieldObjectShadows(this, trees[0]);
    DrawFieldObjectShadows(this, trees[1]);
    lbl_80349070.End();

    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    GXSetAlphaCompare(GX_GREATER, 127, GX_AOP_OR, GX_GREATER, 127);
    GXSetBlendMode(GX_BM_NONE, GX_BL_ONE, GX_BL_ZERO, GX_LO_CLEAR);

    lbl_80349068 = trees[0];
    lbl_8034906C = trees[1];
    DrawFieldObjectTree(this, trees[0]);
    DrawFieldObjectTree(this, trees[1]);
    return 0;
}

#ifdef AWL_HOST
extern "C" Task* AwlCreateMapObjects(const char* file, int line) {
    MapObjects* objects = new (file, line) MapObjects;
    OpenEnvironmentMapObjects(objects, NULL);
    return objects;
}

extern "C" void AwlCloseMapObjects(Task* task) {
    CloseEnvironmentMapObjects(static_cast<MapObjects*>(task));
}
#endif
