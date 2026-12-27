#include "game/MemoryCards.h"
#include "game/Field.h"

extern "C" {
void CARDInit();
void PlayMenuSequence(s32, s32);
void ReleaseManagedFile(s32, s32);
void CloseDisplayTexturePalette(void*);
extern u32 titleHeader;
extern u32 titleTextures;
extern u32 logoHeader;
extern u32 logoTextures;
extern s32 gFilesAlias;
extern void* gSceneController;

void ReleaseTitleScreenAssets() {
    if ((u32)titleTextures != 0U) {
        CloseDisplayTexturePalette(&titleTextures);
        titleTextures = 0U;
    }
    if ((u32)titleHeader != 0U) {
        ReleaseManagedFile(gFilesAlias, titleHeader);
        titleHeader = 0U;
    }
}

void BeginTitleMenu(void* self) {
    if (Field<s32>(gSceneController, 0x60) != 0x2E) {
        PlayMenuSequence(Field<s32>(self, 0x5A0), 0x1D);
    }
    Field<s32>(self, 0x5AC) = 3;
    Field<s32>(self, 0x5B4) = 0;
}

void ReleaseLogoScreenAssets() {
    if ((u32)logoTextures != 0U) {
        CloseDisplayTexturePalette(&logoTextures);
        logoTextures = 0U;
    }
    if ((u32)logoHeader != 0U) {
        ReleaseManagedFile(gFilesAlias, logoHeader);
        logoHeader = 0U;
    }
}
}

namespace MemoryCards {
Manager::Manager() {
    CARDInit();
}
} // namespace MemoryCards
