#include "game/Camera.h"
#include "game/DisplayObject.h"
#include "game/Field.h"
#include "game/MapItemActor.h"
#include "dolphin/types.h"
#ifdef AWL_HOST
#include "game/MapItemEntity.h"
#include "game/SaveGame.h"
#endif

extern "C" {
void PSMTXTrans(MtxPtr, f32, f32, f32);
MtxPtr GetCameraView(Camera*);

#ifdef AWL_HOST
s32 DrawStoredItem(StoredItem* self, u32) {
    const Vec& position = self->position;
    PSMTXTrans(self->model->Matrix(), position.x, position.y, position.z);
    self->model->Draw(gCamera->View(), 0);
#else
s32 DrawStoredItem(void* self, u32 events) {
    const Vec& position = Field<Vec>(self, 0x4C);
    PSMTXTrans(Field<GplInstance*>(self, 0xD8)->Matrix(), position.x, position.y, position.z);
    Field<GplInstance*>(self, 0xD8)->Draw(GetCameraView(gCamera), 0);
#endif
    return 0;
}
}

LinkedActor::~LinkedActor() {}

PositionedActor::~PositionedActor() {}

MapItemActor::~MapItemActor() {}

struct ItemIdPool {
    s32* ids;
    s32 count;
};

extern "C" s32 PopMapItemId(ItemIdPool* pool) {
    --pool->count;
    return pool->ids[pool->count];
}

#ifdef AWL_HOST
extern "C" bool HasCaughtAllFish(SaveGame* self) {
#else
extern "C" bool HasCaughtAllFish(void* self) {
#endif
    for (s32 i = 0; i < 16; ++i) {
#ifdef AWL_HOST
        u32 flags = self->flags;
#else
        u32 flags = Field<u32>(self, 0x299FC);
#endif
        if (!(flags & (1u << i))) {
            return false;
        }
    }
    return true;
}
