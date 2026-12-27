#ifdef AWL_HOST
#include "game/FacilityStorage.h"
#endif
#include "game/Field.h"
#include "game/Virtual.h"
#include "wlp0/states/MiniObjectFacility.h"

struct MessageSource {
    const u8* Get(u32, u32);
};

extern "C" {
extern const s32 facilityItemBoxChoices[4];
extern MessageSource* gMessageBank;
extern void* gDialogTask;
#ifndef AWL_HOST
extern u8* gSaveGame;
#endif

void SetDialogueString(void*, s32, const u8*);
#ifdef AWL_HOST
#include "game/DialoguePrompt.h"
#else
s32 TryOpenDialogueWindow(void*, s32, s32, s32, s32, s32, s32, s32);
#endif

static inline void* GetMessageWindow() {
    return gDialogTask;
}

static inline MessageSource* Messages() {
    return gMessageBank;
}

static inline s32 GetFacilityItem(MiniObjectFacility* self) {
#ifdef AWL_HOST
    return FacilityBoxItem(self->item);
#else
    typedef Method1<4, 0x24, s32, s32> Inventory;
    Inventory& inventory = Field<Inventory>(gSaveGame, 0x118C8);
    s32 selection = FACILITY_ITEM(self);
    u32 i = 0;
    s32 count = 0;
    for (; i < 4; ++i) {
        if (inventory.Invoke(facilityItemBoxChoices[i]) && count++ == selection) {
            return facilityItemBoxChoices[i];
        }
    }
    return 0;
#endif
}

s32 ShowMiniItemWithdrawalPrompt(MiniObjectFacility* self) {
    void* message = GetMessageWindow();
    const u8* name = Messages()->Get(0x44, GetFacilityItem(self));
    SetDialogueString(message, 0, name);
    return TryOpenDialogueWindow(message, 1, 0x33, 0xA1, -1, 0x70, 0, 0);
}
}
