#ifndef GAME_PRELOAD_H
#define GAME_PRELOAD_H

#include "game/Singleton.h"
#include "game/Texture.h"

struct PreloadTexture {
    PreloadTexture();
    virtual ~PreloadTexture();

    GXTexRegion region;
    GXTexObj texture;
    u32 even;
    u32 odd;
};

struct PreloadGroup {
    PreloadGroup();
    virtual ~PreloadGroup();
    PreloadTexture* textures;
};

struct PreloadBank {
    u32 base;
    u32 capacity;
    u32 used;
};

struct PreloadManager;
extern PreloadManager* gPreloadManager;

struct PreloadManager : Singleton<PreloadManager, &gPreloadManager> {
    PreloadManager();
    virtual ~PreloadManager();
    PreloadGroup groups[7];
    PreloadTexture texture;
    PreloadBank banks[2];
};

extern "C" {
void PreloadFontAndMapTextures(PreloadManager* self);
PreloadTexture* GetPreloadedTexture(PreloadManager* self, s32 group, s32 index);
PreloadTexture* GetPreloadedWaterBumpTexture(PreloadManager* self);
void BindPreloadedTexture(PreloadTexture* self, GXTexMapID map);
}

#endif
