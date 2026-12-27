#include "game/OrderSlots.h"
#ifdef AWL_HOST
#include "game/FileManager.h"
#endif

struct FileManager;

struct CardMenuSlot {
    IconPicture panel;
    IconLabel player;
    IconLabel chapter;
    IconLabel farm;
    IconLabel year;
    IconLabel season;
    IconLabel day;
    IconLabel time;
};

extern "C" {
void __dl__FPv(void*);
void ReleaseAlternateMenuGraphics();
void DestroyConsoleItem(IconPicture*, s16);
void DestroyMenuLabel(IconLabel*, s16);
void ReleaseManagedFile(FileManager*, void*);
void CloseDisplayTexturePalette(TexturePalette**);
extern AgcHeader* assetsHeader;
extern TexturePalette* assetsTextures;
extern AgcHeader* saveLoadHeader;
extern TexturePalette* saveLoadTextures;
extern FileManager* gFilesAlias;

void ReleaseAssetsMenuGraphics() {
    if (assetsTextures) {
        CloseDisplayTexturePalette(&assetsTextures);
        assetsTextures = NULL;
    }
    if (assetsHeader) {
        ReleaseManagedFile(gFilesAlias, assetsHeader);
        assetsHeader = NULL;
    }
    ReleaseAlternateMenuGraphics();
}

CardMenuSlot* DestroyCardMenuSlot(CardMenuSlot* slot, s16 deleteFlag) {
    if (slot) {
        DestroyMenuLabel(&slot->time, -1);
        DestroyMenuLabel(&slot->day, -1);
        DestroyMenuLabel(&slot->season, -1);
        DestroyMenuLabel(&slot->year, -1);
        DestroyMenuLabel(&slot->farm, -1);
        DestroyMenuLabel(&slot->chapter, -1);
        DestroyMenuLabel(&slot->player, -1);
        DestroyConsoleItem(&slot->panel, -1);
        if (deleteFlag > 0) {
            __dl__FPv(slot);
        }
    }
    return slot;
}

void ReleaseCardMenuGraphics() {
    if (saveLoadTextures) {
#ifdef AWL_HOST
        gFiles->Release(saveLoadTextures);
#else
        CloseDisplayTexturePalette(&saveLoadTextures);
#endif
        saveLoadTextures = NULL;
    }
    if (saveLoadHeader) {
#ifdef AWL_HOST
        gFiles->Release(saveLoadHeader);
#else
        ReleaseManagedFile(gFilesAlias, saveLoadHeader);
#endif
        saveLoadHeader = NULL;
    }
    ReleaseAlternateMenuGraphics();
}
}
