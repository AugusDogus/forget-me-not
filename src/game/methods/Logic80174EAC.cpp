#include "game/FileBuffer.h"
#include "game/Gpl.h"
#include "game/Preload.h"
#include "game/ResourceArchive.h"
#include "game/Screen.h"

extern "C" {
u16 preloadDrawSyncToken;
void LoadPreloadGroup(PreloadGroup*, TexturePalette*);
void InitializePreloadBank(PreloadBank*, u32, u32);
void PreloadTextureObject(PreloadTexture*, const GXTexObj*);
GXTexObj* LoadWaterNormalMap();
void ReleaseWaterNormalMap();
}

static inline void WaitForPreload() {
    while (preloadDrawSyncToken != GXReadDrawSync()) {
    }
    preloadDrawSyncToken = preloadDrawSyncToken == 0x10 ? 0x11 : 0x10;
}

static inline void LoadGroup(PreloadGroup* group, const char* path) {
    TexturePalette* palette;
    LoadTexturePalette(&palette, path);
    GXSetDrawSync(preloadDrawSyncToken);
    LoadPreloadGroup(group, palette);
    WaitForPreload();
    CloseTexturePalette(&palette);
}

extern "C" void PreloadFontAndMapTextures(PreloadManager* self) {
    ResourceArchive archive;
    FileBuffer file;
    LoadGroup(&self->groups[0], "font.tpl");
    LoadGroup(&self->groups[1], "mapwindow.tpl");
    LoadGroup(&self->groups[2], "maplamp.tpl");
    LoadGroup(&self->groups[3], "cloud.tpl");
    LoadGroup(&self->groups[4], "sun.tpl");
    LoadGroup(&self->groups[5], "moon.tpl");
    LoadGroup(&self->groups[6], "mapwater.tpl");
    GXTexObj* image = LoadWaterNormalMap();
    GXSetDrawSync(preloadDrawSyncToken);
    PreloadTextureObject(&self->texture, image);
    WaitForPreload();
    ReleaseWaterNormalMap();
    gScreen->SetDrawSync();
}

PreloadManager::PreloadManager() : Singleton<PreloadManager, &gPreloadManager>(this) {
    InitializePreloadBank(&banks[0], 0x18000, 0x68000);
    InitializePreloadBank(&banks[1], 0x98000, 0x68000);
    preloadDrawSyncToken = 0x10;
}

PreloadManager::~PreloadManager() {}

PreloadTexture::~PreloadTexture() {}
