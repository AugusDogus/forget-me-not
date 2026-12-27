#include "game/Directions.h"
#include "game/DisplayObject.h"
#include "game/Memory.h"
#include "game/ObjectTree.h"
#include "game/ResourceArchive.h"
#include "game/WildPlant.h"

#ifdef AWL_HOST
#include "game/ObjectPool.h"
#include "sdk/boot.h"
typedef ObjectPool WildPlantPool;
#else
struct WildPlantPool {
    WildPlantPool();
    virtual ~WildPlantPool();
    u8 fields[0x20];
};
#endif

ResourceArchive wildPlantArchive;
WildPlantPool wildPlantPool;

extern "C" {
extern const char* lbl_80348800;
extern const char* lbl_80348804;
#ifdef AWL_HOST
s32 SetActorPosition(ItemGroup59*, Vec*);
#else
void InitializeRingBuffer(WildPlantPool*, u8**, u32, u32, u8*);
void ReleaseRingBufferStorage(WildPlantPool*);
void* AllocateRingBufferSlot(WildPlantPool*, const char*, s32);
#endif
double cos(double);
}

inline void* WildPlant::operator new(size_t, const char* file, s32 line) {
#ifdef AWL_HOST
    return AllocateRingBufferSlot(&wildPlantPool);
#else
    return AllocateRingBufferSlot(&wildPlantPool, file, line);
#endif
}

#ifdef AWL_HOST
extern "C" Task* AwlCreateWildPlantManager(const char* file, int line) {
    WildPlantManager* manager = new (file, line) WildPlantManager;
    manager->Load();
    return manager;
}

extern "C" void AwlDestroyWildPlantManager() {
    delete gWildPlantManager;
}
#endif

WildPlantManager::~WildPlantManager() {
    Clear();
    Close();
}

void WildPlantManager::Load() {
    if (!resource) {
        LoadTexturedGpl(&resource, lbl_80348804);
    }
    for (u16 i = 0; i < ModelCount; ++i) {
        if (!models[i]) {
            CreateDisplayObject(&models[i], resource, i, 0);
        }
    }
    if (!wildPlantArchive.owned) {
        u32 capacity = 0;
        wildPlantArchive.Load(lbl_80348800);
        for (u32 i = 1; i < wildPlantArchive.handle.entryNum; ++i) {
            ObjectTreeData* tree = static_cast<ObjectTreeData*>(wildPlantArchive.At(i));
            tree->Relocate();
            if (capacity < tree->root.count) {
                capacity = tree->root.count;
            }
        }
        InitializeRingBuffer(&wildPlantPool, 0, capacity, sizeof(WildPlant), 0);
    }
}

void WildPlantManager::Close() {
    for (u16 i = 0; i < ModelCount; ++i) {
        ReleaseDisplayObject(&models[i]);
    }
    CloseGpl(&resource);
    wildPlantArchive.Close();
    ReleaseRingBufferStorage(&wildPlantPool);
}

struct WildPlantCursor {
    enum { MaxDepth = 16, BranchCount = 4 };

    struct Frame {
        ObjectNode* node;
        u32 branch;
    };

    s32 depth;
    u32 offset;
    Frame stack[MaxDepth];

    WildPlantCursor() : depth(-1) {}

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

    void Next() {
        while (depth >= 0) {
            Frame& frame = stack[depth];
            while (frame.branch < BranchCount) {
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

void WildPlantManager::Populate(s32 season) {
    ObjectTreeData* tree = static_cast<ObjectTreeData*>(wildPlantArchive.At(season + 1));
    WildPlantCursor cursor;

    FieldPlacementSave* save = gSaveGame;
    Clear();
    ObjectNode* node;
    for (cursor.Begin(&tree->root); (node = cursor.Current()) != 0; cursor.Next()) {
        if (cursor.stack[cursor.depth].node->Leaf()) {
            for (u32 i = 0; i < node->count; ++i) {
                ObjectPoint* point = &node->points[i];
#ifdef AWL_HOST
                Spawn(point->id, &point->transform, &save->savedFlags[i]);
#else
                Spawn(point->id, &point->transform, &save->plants[i]);
#endif
            }
        }
    }
}

void WildPlantManager::Clear() {
    Link* end = &tail;
    Link* link = head.next;
    while (link != end) {
        WildPlant* object = link->value;
        link = link->next;
        delete object;
    }
    nextId = FirstId;
}

void WildPlantManager::Spawn(s32 type, Mtx* transform, WildPlantState* data) {
    enum { UpdatePriority = 0x7000 };
    if (nextId >= Limit) {
        return;
    }
    Vec position;
    position.x = (*transform)[0][3];
    position.y = (*transform)[1][3];
    position.z = (*transform)[2][3];
    Vec heading;
    PSMTXMultVecSR(*transform, &unitZ, &heading);
    WildPlant* plant = new ("ObjectWildPlant.cpp", 564) WildPlant(type, nextId, data);
#ifdef AWL_HOST
    SetActorPosition(plant, &position);
#else
    plant->SetPosition(&position);
#endif
    plant->direction = heading;
    plant->cosine = cos(3.14159265358979323846f);
    plant->model = Model(type);
    plant->matrix = *transform;
    Append(plant);
    ++nextId;
    gTasks->Register(plant, UpdatePriority);
}

char wildPlantTreePath[] = "wildplant-oqt.arc";
char wildPlantModelPath[] = "wildplant.gpl";
