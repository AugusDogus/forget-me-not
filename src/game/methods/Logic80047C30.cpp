#include "game/PlayerFields.h"
#ifdef AWL_HOST
#include "game/SaveGame.h"
#endif
#include "game/Virtual.h"
#include "game/states/ObjectSyosakuState.h"

typedef Method3<4, 0x30, s32, s32, s32, s32> ItemStore;

extern "C" {
void RefreshPlayerHeldItemModel(void*);
s32 ChangePlayerState(void*, s32);
#ifdef AWL_HOST
void SetActorDisplayHeldItem(ResidentSlot*, GplInstance*);
u8 IsCurrentMotionFinished(const MotionSequence*);
#else
void SetActorDisplayHeldItem(s32, s32);
u8 IsCurrentMotionFinished(s32);
extern u8* gSaveGame;
#endif

void StorePlayerDigFind(ObjectSyosakuState* self, StateEvent*) {
#ifdef AWL_HOST
    if (IsCurrentMotionFinished(PLAYER_PLAYBACK(self))) {
        gSaveGame->digFindBox.Change(gSaveGame->report.value, 1, -1);
        Player(self).status->item = 0x4FF;
        RefreshPlayerHeldItemModel(self);
        SetActorDisplayHeldItem(Player(self).display, Player(self).primary);
#else
    if (IsCurrentMotionFinished(Field<s32>(self, 0xBC) + 0x54)) {
        ItemStore& store = Field<ItemStore>(gSaveGame, 0x1188C);
        store.Invoke(Field<s32>(gSaveGame, 0x14D28), 1, -1);
        Field<s32>(Field<void*>(self, 0x135C), 0x144) = 0x4FF;
        RefreshPlayerHeldItemModel(self);
        SetActorDisplayHeldItem(Field<s32>(self, 0xBC), Field<s32>(self, 0x1454));
#endif
        ChangePlayerState(self, 0);
    }
}
}
