#include "game/Field.h"

extern "C" {
void ReleaseMotionSlot(s32);
void ReleaseChapterCharacterModel(s32);
void ReleaseAlternateMenuGraphics();
void ReleaseMenuShadows();
void ReleaseMenuDateLabels();
void ReleaseManagedFile(s32, s32);
void CloseDisplayTexturePalette(void*);
extern u32 cookingHeader;
extern u32 cookingTextures;
extern u32 breedHeader;
extern u32 breedTextures;
extern s32 gFilesAlias;

void ReleaseCookingMenuResources() {
    if ((u32)cookingTextures != 0U) {
        CloseDisplayTexturePalette(&cookingTextures);
        cookingTextures = 0U;
    }
    if ((u32)cookingHeader != 0U) {
        ReleaseManagedFile(gFilesAlias, cookingHeader);
        cookingHeader = 0U;
    }
    ReleaseMenuDateLabels();
    ReleaseAlternateMenuGraphics();
}

void ReleaseBreedingMenuResources() {
    if ((u32)breedTextures != 0U) {
        CloseDisplayTexturePalette(&breedTextures);
        breedTextures = 0U;
    }
    if ((u32)breedHeader != 0U) {
        ReleaseManagedFile(gFilesAlias, breedHeader);
        breedHeader = 0U;
    }
    ReleaseMenuDateLabels();
    ReleaseAlternateMenuGraphics();
    ReleaseChapterCharacterModel(0x26);
    ReleaseMotionSlot(0x39);
    ReleaseMenuShadows();
}
}
