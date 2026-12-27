#include "game/Scene.h"
#include "game/Memory.h"
#include "game/ObjectTree.h"
#include "game/Room.h"
#include "game/FieldActor.h"
#include "game/Directions.h"

struct DoorCursor {
    struct Frame {
        ObjectNode* node;
        u32 branch;
    };

    s32 depth;
    u32 offset;
    Frame stack[16];

    DoorCursor() : depth(-1) {}

    void Begin(ObjectNode* root) {
        depth = 0;
        stack[0].node = root;
        stack[0].branch = 0;
        offset = 0;
    }

    ObjectNode* Current() const {
        if (depth < 0) {
            return NULL;
        }
        return stack[depth].node;
    }
};

struct DoorList {
    ObjectTreeData* tree;
    u32 count;
};

extern "C" SceneController* gSceneController;

static inline DoorActor* CreateDoor(const ObjectPoint* point) {
    Vec position = {0.0f, 0.0f, 0.0f};
    position.x = point->transform[0][3];
    position.y = point->transform[1][3];
    position.z = point->transform[2][3];
    Vec facing = unitZ;
    PSMTXMultVecSR(point->transform, &facing, &facing);
    // Both scene modes use the same half-unit setback.
    f32 distance = gSceneController->currentMode == 1 ? -0.5f : -0.5f;
    Vec offset;
    PSVECScale(&facing, &offset, distance / PSVECMag(&facing));
    PSVECAdd(&position, &offset, &position);
    return new ("MapChangePoint.cpp", 46)
        DoorActor(MapChangePoint(point->id).ObjectId(), &position, &facing, point->id);
}

static inline u32 CreateDoors(ObjectNode* node, DoorActor** actors) {
    u32 count = 0;
    for (u32 i = 0; i < node->count; ++i) {
        const ObjectPoint* point = node->Point(i);
        actors[count] = CreateDoor(point);
        ++count;
    }
    return count;
}

extern "C" u32 CreateMapDoorActors(DoorList* self, DoorActor** actors) {
    DoorCursor cursor;
    cursor.Begin(&self->tree->root);
    ObjectNode* node = cursor.Current();
    u32 count = CreateDoors(node, actors);
    self->count = count;
    return self->count;
}
