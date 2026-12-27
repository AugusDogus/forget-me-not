#include "game/MemoryCards.h"
#include "game/Field.h"
#ifdef AWL_HOST
#include "game/FileManager.h"
#include "game/Scene.h"
#include "wlp1/SystemScreens.h"
#endif

extern "C" {
void CARDInit();
#ifdef AWL_HOST
void PlayMenuSequence(SoundManager*, u16);
extern AgcHeader* titleHeader;
extern TexturePalette* titleTextures;
extern AgcHeader* logoHeader;
extern TexturePalette* logoTextures;
extern SceneController* gSceneController;

static void ReleaseScreenAssets(AgcHeader*& header, TexturePalette*& textures) {
    if (textures) {
        gFiles->Release(textures);
        textures = NULL;
    }
    if (header) {
        gFiles->Release(header);
        header = NULL;
    }
}

void ReleaseTitleScreenAssets() {
    ReleaseScreenAssets(titleHeader, titleTextures);
}

void BeginTitleMenu(TitleScreen::Screen* self) {
    if (gSceneController->lastScene != 0x2E) {
        PlayMenuSequence(self->sound, 0x1D);
    }
    self->state = 3;
    self->idleFrames = 0;
}

void ReleaseLogoScreenAssets() {
    ReleaseScreenAssets(logoHeader, logoTextures);
}
#else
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
#endif
}

namespace MemoryCards {
Manager::Manager() {
    CARDInit();
}
} // namespace MemoryCards
