#include "game/Field.h"
#include "game/Virtual.h"
#include "game/states/ObjectSyosakuState.h"

typedef Method3<4, 0x30, s32, s32, s32, s32> ItemStore;

extern "C" {
void RefreshPlayerHeldItemModel(void*);
s32 ChangePlayerState(void*, s32);
void SetActorDisplayHeldItem(s32, s32);
u8 IsCurrentMotionFinished(s32);
extern u8* gSaveGame;

void StorePlayerDigFind(ObjectSyosakuState* self, StateEvent*) {
    if (IsCurrentMotionFinished(Field<s32>(self, 0xBC) + 0x54)) {
        ItemStore& store = Field<ItemStore>(gSaveGame, 0x1188C);
        store.Invoke(Field<s32>(gSaveGame, 0x14D28), 1, -1);
        Field<s32>(Field<void*>(self, 0x135C), 0x144) = 0x4FF;
        RefreshPlayerHeldItemModel(self);
        SetActorDisplayHeldItem(Field<s32>(self, 0xBC), Field<s32>(self, 0x1454));
        ChangePlayerState(self, 0);
    }
}
}
