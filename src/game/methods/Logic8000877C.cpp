#include "game/MapItemActor.h"
#include "game/Directions.h"
#include "game/DisplayObject.h"
#include "game/MapWorld.h"
#include "game/Item.h"
#include "game/Memory.h"

#ifdef AWL_HOST
#include "game/MapItemEntity.h"
typedef StoredDrop StoredItemData;
#else
struct StoredItemData {
    s32 id;
    s32 room;
    Vec position;
    s32 slot;
};

struct StoredItem : MapItemActor, TaskLinks {
    StoredItemData* data;
    s32 state;
    GplInstance* model;

    StoredItem(StoredItemData* item);
    virtual ~StoredItem();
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
extern u8 lbl_802E8E9C[];
s32 ReserveMapDropActorId(void*, s32);
void ReleaseMapDropActorId(void*, s32);
void ReleaseMapDropModel(void*, GplInstance*);
void FreeRingBufferSlot(void*, void*);
f64 cos(f64);
void* AllocateMapItemModel(void*);
void PlaceItemModel(GplInstance**, void*);
void SetItemSymbolModel(const ItemInfo**, GplInstance**);
void EnterStoredItemState(StoredItem*, s32);
}

StoredItem::StoredItem(StoredItemData* item)
#ifdef AWL_HOST
    : MapItemStates(ReserveMapDropActorId(gMapItemObjects, item->stamp)), data(item) {
#else
    : MapItemActor(ReserveMapDropActorId(gMapItemObjects, item->slot)), data(item) {
#endif
    Vec point;
    point.x = item->position.x;
    point.y = item->position.y;
    point.z = item->position.z;
    point.y = gMapWorld->GroundHeight(&point);
    SetLocation(item->room, &point);
    cosine = cos(3.1415927f);
    rangeSquared = 2.25f;
    PlaceItemModel(&model, AllocateMapItemModel(gMapItemObjects));
    s32 itemId = data->id;
    const ItemInfo* info = itemTable;
    info += itemId;
    SetItemSymbolModel(&info, &model);
    EnterStoredItemState(this, 0);
}

inline TaskLinks::~TaskLinks() {}

inline void StoredItem::operator delete(void* memory) {
    FreeRingBufferSlot(lbl_802E8E9C, memory);
}

StoredItem::~StoredItem() {
    ReleaseMapDropActorId(gMapItemObjects, id);
    ReleaseMapDropModel(gMapItemObjects, model);
    model = NULL;
    EnterStoredItemState(this, 0);
}
