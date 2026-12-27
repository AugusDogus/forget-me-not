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
extern u8* gSaveGame;

void SetDialogueString(void*, s32, const u8*);
s32 TryOpenDialogueWindow(void*, s32, s32, s32, s32, s32, s32, s32);

static inline void* GetMessageWindow() {
    return gDialogTask;
}

static inline MessageSource* Messages() {
    return gMessageBank;
}

static inline s32 GetFacilityItem(MiniObjectFacility* self) {
    typedef Method1<4, 0x24, s32, s32> Inventory;
    Inventory& inventory = Field<Inventory>(gSaveGame, 0x118C8);
    s32 selection = Field<s32>(self, 0x108);
    u32 i = 0;
    s32 count = 0;
    for (; i < 4; ++i) {
        if (inventory.Invoke(facilityItemBoxChoices[i]) && count++ == selection) {
            return facilityItemBoxChoices[i];
        }
    }
    return 0;
}

s32 ShowMiniItemWithdrawalPrompt(MiniObjectFacility* self) {
    void* message = GetMessageWindow();
    const u8* name = Messages()->Get(0x44, GetFacilityItem(self));
    SetDialogueString(message, 0, name);
    return TryOpenDialogueWindow(message, 1, 0x33, 0xA1, -1, 0x70, 0, 0);
}
}
