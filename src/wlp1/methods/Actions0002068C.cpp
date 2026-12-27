#include "game/Field.h"

extern "C" {
void ReleaseOrderIconResources();
void ReleaseAlternateMenuGraphics();
void ReleaseManagedFile(s32, s32);
void CloseDisplayTexturePalette(void*);
extern u32 orderHeader;
extern u32 orderTextures;
extern s32 gFilesAlias;

void ReleaseOrderMenuResources() {
    if ((u32)orderTextures != 0U) {
        CloseDisplayTexturePalette(&orderTextures);
        orderTextures = 0U;
    }
    if ((u32)orderHeader != 0U) {
        ReleaseManagedFile(gFilesAlias, orderHeader);
        orderHeader = 0U;
    }
    ReleaseOrderIconResources();
    ReleaseAlternateMenuGraphics();
}
}
