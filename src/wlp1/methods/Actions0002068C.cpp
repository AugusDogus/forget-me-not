#include "game/Field.h"

#ifdef AWL_HOST
struct AgcHeader;
struct FileManager;
struct TexturePalette;
#endif

extern "C" {
void ReleaseOrderIconResources();
void ReleaseAlternateMenuGraphics();
#ifdef AWL_HOST
void ReleaseManagedFile(FileManager*, void*);
void CloseDisplayTexturePalette(TexturePalette**);
extern AgcHeader* orderHeader;
extern TexturePalette* orderTextures;
extern FileManager* gFilesAlias;
#else
void ReleaseManagedFile(s32, s32);
void CloseDisplayTexturePalette(void*);
extern u32 orderHeader;
extern u32 orderTextures;
extern s32 gFilesAlias;
#endif

void ReleaseOrderMenuResources() {
#ifdef AWL_HOST
    if (orderTextures) {
        CloseDisplayTexturePalette(&orderTextures);
        orderTextures = NULL;
    }
    if (orderHeader) {
        ReleaseManagedFile(gFilesAlias, orderHeader);
        orderHeader = NULL;
    }
#else
    if ((u32)orderTextures != 0U) {
        CloseDisplayTexturePalette(&orderTextures);
        orderTextures = 0U;
    }
    if ((u32)orderHeader != 0U) {
        ReleaseManagedFile(gFilesAlias, orderHeader);
        orderHeader = 0U;
    }
#endif
    ReleaseOrderIconResources();
    ReleaseAlternateMenuGraphics();
}
}
