#include "game/MapItemActor.h"
#include "game/Directions.h"
#include "game/DisplayObject.h"
#include "game/MapWorld.h"
#include "game/Item.h"
#include "game/Memory.h"
#include "game/Field.h"
#include "game/Camera.h"

#ifdef AWL_HOST
#include "game/MapItemEntity.h"
typedef StoredMapItem GroundItem;
#else
struct GroundItem {
    s32 id;
    s32 room;
    Vec position;
};

struct ItemMotion {
    Vec position;
    Vec velocity;
    Vec offset;
    f32 speed;
    bool active;
    s32 field2C;
    s32 field30;

    ItemMotion()
        : position(origin), velocity(origin), offset(origin), speed(0.2f), active(true), field2C(0),
          field30(0) {}
};

struct MapItemEntity : MapItemActor, TaskLinks {
    GroundItem* data;
    s32 state;
    s32 fieldD8;
    ItemMotion motion;
    GplInstance* model;
    bool hidden;

    MapItemEntity(GroundItem* item);
    virtual ~MapItemEntity();
    virtual s32 LateUpdate(u32);
    virtual s32 Draw(u32);
    virtual s32 BeginUpdate(u32);
    virtual s32 Tick(u32);
    virtual s32 EndUpdate(u32);
    virtual void GetTarget(TargetId*);
    virtual s32 Receive(ItemMessage*);
    static void operator delete(void* memory);
};
#endif

extern "C" {
extern void* gMapItemObjects;
extern u8 mapItemObjectPool[];
s32 PopMapItemId(void*);
void PushMapItemId(void*, s32);
void ReleaseMapItemModel(void*, GplInstance*);
void FreeRingBufferSlot(void*, void*);
void StartItemMotion(ItemMotion*, Vec*);
f64 cos(f64);
void* AllocateMapItemModel(void*);
void PlaceItemModel(GplInstance**, void*);
void SetItemSymbolModel(const ItemInfo**, GplInstance**);
void EnterMapItemState(MapItemEntity*, s32);
}

MapItemEntity::MapItemEntity(GroundItem* item)
#ifdef AWL_HOST
    : MapItemStates(PopMapItemId(gMapItemObjects)), data(item), blinkFrames(0), hidden(false) {
#else
    : MapItemActor(PopMapItemId(gMapItemObjects)), data(item), hidden(false) {
#endif
    Vec point = item->position;
    f32 height = gMapWorld->GroundHeight(&point);
    if (point.y < height) {
        point.y = height;
    }
    SetLocation(item->room, &point);
    StartItemMotion(&motion, &point);
    cosine = cos(3.1415927f);
    rangeSquared = 2.25f;
    PlaceItemModel(&model, AllocateMapItemModel(gMapItemObjects));
    s32 itemId = data->id;
    const ItemInfo* info = itemTable;
    info += itemId;
    SetItemSymbolModel(&info, &model);
    EnterMapItemState(this, 1);
}

inline TaskLinks::~TaskLinks() {}

inline void MapItemEntity::operator delete(void* memory) {
    FreeRingBufferSlot(mapItemObjectPool, memory);
}

MapItemEntity::~MapItemEntity() {
    PushMapItemId(gMapItemObjects, id);
    ReleaseMapItemModel(gMapItemObjects, model);
    model = NULL;
    Vec point = data->position;
    point.y = gMapWorld->GroundHeight(&point);
    data->position = point;
}

extern "C" {
void PSMTXTrans(MtxPtr, f32, f32, f32);
MtxPtr GetCameraView(Camera*);

#ifdef AWL_HOST
s32 DrawMapItemEntity(MapItemEntity* self, u32) {
    if (!self->hidden) {
        const Vec& position = self->position;
        PSMTXTrans(self->model->Matrix(), position.x, position.y, position.z);
        self->model->Draw(gCamera->View(), 0);
    }
#else
s32 DrawMapItemEntity(void* self) {
    if (Field<bool>(self, 0x114)) {
        return 0;
    }
    Vec& position = Field<Vec>(self, 0x4C);
    PSMTXTrans(Field<GplInstance*>(self, 0x110)->Matrix(), position.x, position.y, position.z);
    Field<GplInstance*>(self, 0x110)->Draw(GetCameraView(gCamera), 0);
#endif
    return 0;
}
}
