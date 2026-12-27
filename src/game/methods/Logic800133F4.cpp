#include "game/FileBuffer.h"
#include "game/ResourceArchive.h"
#include "game/Field.h"
#include "game/Rucksack.h"
#include "game/ToolRack.h"
#ifdef AWL_HOST
#include "game/SaveGame.h"
#endif

static FileBuffer sceneBuffer;
static ResourceArchive sceneArchive;

extern "C" {
#ifndef AWL_HOST
extern u8* gSaveGame;
#endif
extern void* gOrderManager;
void SettleChapterFarmOrders(void*);
void UpdateToolRackUpgrades(ToolRack*);

void UpgradeChapterTools(u32 chapter) {
    if (chapter >= 5) {
        return;
    }
    SettleChapterFarmOrders(gOrderManager);
#ifdef AWL_HOST
    gSaveGame->toolRack.UpdateUpgrades();
    gSaveGame->rucksack.UpgradeTools();
    s32& item = gSaveGame->player.item;
#else
    UpdateToolRackUpgrades(&Field<ToolRack>(gSaveGame, 0x1550));
    Field<Rucksack>(gSaveGame, 0x50).UpgradeTools();
    s32& item = Field<s32>(gSaveGame, 0x11CC4);
#endif
    switch (item) {
    case 0x4EE:
        item = 0x4F1;
        break;
    case 0x4FC:
        item = 0x4FD;
        break;
    case 0x4E6:
        item = 0x4EA;
        break;
    case 0x4E7:
        item = 0x4EB;
        break;
    case 0x4DF:
        item = 0x4E3;
        break;
    case 0x4E0:
        item = 0x4E4;
        break;
    case 0x4F8:
        item = 0x4F9;
        break;
    case 0x4F6:
        item = 0x4F7;
        break;
    case 0x4ED:
        item = 0x4F0;
        break;
    }
}
}
