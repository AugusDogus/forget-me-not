#ifndef GAME_MAP_OBJECTS_H
#define GAME_MAP_OBJECTS_H

#include "game/ActorModel.h"
#include "game/FieldActor.h"
#include "game/MapListener.h"
#include "game/MapObject.h"
#include "game/ObjectTree.h"

struct FieldModel {
    ActorModel* model;
    Skeleton* skeleton;
};

#ifdef AWL_HOST
#include "sdk/field_objects.h"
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

struct CollisionItem {
    CollisionItem();
    ~CollisionItem();

    ObjectId id;
    MapObject object;
    s32 condition;
    VisibilityObject visibility;
};
#endif

struct CollisionTree : ObjectTree {
    CollisionTree(void* data);
    virtual ~CollisionTree() { delete[] objects; }

    CollisionItem* objects;
};

struct FieldActorList : IntrusiveList<InteractableActor> {
    virtual ~FieldActorList() {}
};

struct MapMainPass : DrawTask {
    virtual ~MapMainPass() {}
    virtual s32 Draw(u32 events);
    ObjectTree* tree;
};

struct MapOverlayPass : DrawTask {
    virtual ~MapOverlayPass() {}
    virtual s32 Draw(u32 events);
    ObjectTree* tree;
};

struct MapObjects : Task, MapListener {
#ifdef AWL_HOST
    MapObjects() : field60(0), field64(0), palette(NULL), owner(NULL) {
        trees[0] = trees[1] = NULL;
    }
#endif
    virtual ~MapObjects() {}
    virtual s32 BeginUpdate(u32 events);
    virtual s32 EndUpdate(u32 events);
    virtual s32 Tick(u32 events);
    virtual s32 LateUpdate(u32 events);
    virtual s32 Draw(u32 events);
    virtual void Open();
    virtual void Close();

    u32 field60;
    u32 field64;
#ifdef AWL_HOST
    TexturePalette* palette;
#else
    void* palette;
#endif
    CollisionTree* trees[2];
    MapMainPass objectsPass;
    MapOverlayPass lightsPass;
    FieldActorList triggers;
    FieldActorList doors;
    void* owner;
};

#ifdef AWL_HOST
extern "C" Task* AwlCreateMapObjects(const char* file, int line);
extern "C" void AwlCloseMapObjects(Task* task);
#endif

#endif
