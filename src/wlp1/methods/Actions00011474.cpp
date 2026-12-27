#include "game/Agc.h"
#include "game/ConsoleMovie.h"
#include "game/DialogText.h"
#include "game/Field.h"

struct FileManager;

using ConsoleMovie::Transition;

extern "C" {
void ReleaseAlternateMenuGraphics();
void ReleaseMenuDateLabels();
s32 DrawOutlinedText(TextRenderer*, const u8*, u32, u32, u32);
void ReleaseManagedFile(FileManager*, void*);
void CloseDisplayTexturePalette(TexturePalette**);
extern AgcHeader* foodStorageHeader;
extern TexturePalette* foodStorageTextures;
extern AgcHeader* storeShelfHeader;
extern TexturePalette* storeShelfTextures;
extern AgcHeader* dairyShipmentHeader;
extern TexturePalette* dairyShipmentTextures;
extern AgcHeader* cropShipmentHeader;
extern TexturePalette* cropShipmentTextures;
extern AgcHeader* nameEntryHeader;
extern TexturePalette* nameEntryTextures;
extern AgcHeader* registerHeader;
extern TexturePalette* registerTextures;
extern AgcHeader* registerIconHeader;
extern TexturePalette* registerIconTextures;
extern AgcHeader* refrigeratorHeader;
extern TexturePalette* refrigeratorTextures;
extern FileManager* gFilesAlias;

void ReleaseRefrigeratorMenuResources() {
    if (refrigeratorTextures) {
        CloseDisplayTexturePalette(&refrigeratorTextures);
        refrigeratorTextures = NULL;
    }
    if (refrigeratorHeader) {
        ReleaseManagedFile(gFilesAlias, refrigeratorHeader);
        refrigeratorHeader = NULL;
    }
    ReleaseAlternateMenuGraphics();
}

void ReleaseFoodStorageMenuResources() {
    if (foodStorageTextures) {
        CloseDisplayTexturePalette(&foodStorageTextures);
        foodStorageTextures = NULL;
    }
    if (foodStorageHeader) {
        ReleaseManagedFile(gFilesAlias, foodStorageHeader);
        foodStorageHeader = NULL;
    }
    ReleaseAlternateMenuGraphics();
}

void ReleaseStoreShelfMenuResources() {
    if (storeShelfTextures) {
        CloseDisplayTexturePalette(&storeShelfTextures);
        storeShelfTextures = NULL;
    }
    if (storeShelfHeader) {
        ReleaseManagedFile(gFilesAlias, storeShelfHeader);
        storeShelfHeader = NULL;
    }
    ReleaseAlternateMenuGraphics();
}

void ReleaseDairyShipmentMenuResources() {
    if (dairyShipmentTextures) {
        CloseDisplayTexturePalette(&dairyShipmentTextures);
        dairyShipmentTextures = NULL;
    }
    if (dairyShipmentHeader) {
        ReleaseManagedFile(gFilesAlias, dairyShipmentHeader);
        dairyShipmentHeader = NULL;
    }
    ReleaseAlternateMenuGraphics();
}

void ReleaseCropShipmentMenuResources() {
    if (cropShipmentTextures) {
        CloseDisplayTexturePalette(&cropShipmentTextures);
        cropShipmentTextures = NULL;
    }
    if (cropShipmentHeader) {
        ReleaseManagedFile(gFilesAlias, cropShipmentHeader);
        cropShipmentHeader = NULL;
    }
    ReleaseAlternateMenuGraphics();
}

void ReleaseNameEntryMenuResources() {
    if (nameEntryTextures) {
        CloseDisplayTexturePalette(&nameEntryTextures);
        nameEntryTextures = NULL;
    }
    if (nameEntryHeader) {
        ReleaseManagedFile(gFilesAlias, nameEntryHeader);
        nameEntryHeader = NULL;
    }
    ReleaseAlternateMenuGraphics();
}

#ifndef AWL_HOST
s32 DrawEnteredName(u8* entry) {
    TextRenderer& font = Field<TextRenderer>(entry, 0xE34);
    const u8* name = entry + 0x10F0;
    return DrawOutlinedText(&font, name, 0, 0, 0);
}
#endif

void ReleaseShopMenuResources() {
    if (registerHeader) {
        CloseDisplayTexturePalette(&registerTextures);
        ReleaseManagedFile(gFilesAlias, registerHeader);
        registerTextures = NULL;
        registerHeader = NULL;
    }
    if (registerIconHeader) {
        CloseDisplayTexturePalette(&registerIconTextures);
        ReleaseManagedFile(gFilesAlias, registerIconHeader);
        registerIconTextures = NULL;
        registerIconHeader = NULL;
    }
    ReleaseMenuDateLabels();
    ReleaseAlternateMenuGraphics();
}

u8 PollShopMenuResult(void* menu, Transition* result) {
    if (result) {
        *result = Field<Transition>(menu, 0x79B0);
    }
    return Field<u8>(menu, 0x79C8);
}
}
