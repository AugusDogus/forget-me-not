#include "game/Field.h"
#ifdef AWL_HOST
struct AgcHeader;
struct FileManager;
struct TexturePalette;
#endif

extern "C" {
void ReleaseMotionSlot(s32);
void ReleaseChapterCharacterModel(s32);
void ReleaseAlternateMenuGraphics();
void ReleaseMenuShadows();
void ReleaseMenuDateLabels();
#ifdef AWL_HOST
void ReleaseManagedFile(FileManager*, void*);
void CloseDisplayTexturePalette(TexturePalette**);
extern AgcHeader* cookingHeader;
extern TexturePalette* cookingTextures;
extern AgcHeader* breedHeader;
extern TexturePalette* breedTextures;
extern FileManager* gFilesAlias;

static void ReleaseMenuResources(AgcHeader*& header, TexturePalette*& textures) {
    if (textures) {
        CloseDisplayTexturePalette(&textures);
        textures = NULL;
    }
    if (header) {
        ReleaseManagedFile(gFilesAlias, header);
        header = NULL;
    }
}
#else
void ReleaseManagedFile(s32, s32);
void CloseDisplayTexturePalette(void*);
extern u32 cookingHeader;
extern u32 cookingTextures;
extern u32 breedHeader;
extern u32 breedTextures;
extern s32 gFilesAlias;
#endif

void ReleaseCookingMenuResources() {
#ifdef AWL_HOST
    ReleaseMenuResources(cookingHeader, cookingTextures);
#else
    if ((u32)cookingTextures != 0U) {
        CloseDisplayTexturePalette(&cookingTextures);
        cookingTextures = 0U;
    }
    if ((u32)cookingHeader != 0U) {
        ReleaseManagedFile(gFilesAlias, cookingHeader);
        cookingHeader = 0U;
    }
#endif
    ReleaseMenuDateLabels();
    ReleaseAlternateMenuGraphics();
}

void ReleaseBreedingMenuResources() {
#ifdef AWL_HOST
    ReleaseMenuResources(breedHeader, breedTextures);
#else
    if ((u32)breedTextures != 0U) {
        CloseDisplayTexturePalette(&breedTextures);
        breedTextures = 0U;
    }
    if ((u32)breedHeader != 0U) {
        ReleaseManagedFile(gFilesAlias, breedHeader);
        breedHeader = 0U;
    }
#endif
    ReleaseMenuDateLabels();
    ReleaseAlternateMenuGraphics();
    ReleaseChapterCharacterModel(0x26);
    ReleaseMotionSlot(0x39);
    ReleaseMenuShadows();
}
}
