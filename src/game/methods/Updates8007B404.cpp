#include "game/Field.h"
#include "game/IdMapController.h"
#include "game/ResidentSlot.h"

struct HeldItem {
    virtual ~HeldItem();
    s32 actor;
    s32 item;
    GplInstance* instance;
};

extern "C" {
void __destroy_arr(void*, void (*)(void*, s32), s32, s32);
void __dl__FPv(void*);
void PlaceItemModel(GplInstance**, void*);
void ReleaseCharacterModel(ResidentResources*);
void DestroyIdRecord(void*, s32);
void ClearResidentMapHistory(IdHistory*);
void ReleaseMotionModels(ResidentPlayback*);
extern u8 lbl_802AABB8[];

void InitializeResidentHeldItemSlot(HeldItem* slot) {
    PlaceItemModel(&slot->instance, NULL);
    slot->actor = -1;
    slot->item = 0;
}

IdHistory* DestroyResidentHistory(IdHistory* history, s16 deleteFlag) {
    if (history) {
        Field<void*>(history, 0) = lbl_802AABB8;
        ClearResidentMapHistory(history);
        __destroy_arr(history->records, &DestroyIdRecord, sizeof(IdRecord), IdHistory::Capacity);
        if (deleteFlag > 0) {
            __dl__FPv(history);
        }
    }
    return history;
}
}

void ResidentSlot::Release() {
    if (active) {
        ReleaseMotionModels(&playback);
        ReleaseCharacterModel(&resources);
        active = false;
        id = -1;
        variant = -1;
    }
}
