#ifndef GAME_TEXTURE_CACHE_H
#define GAME_TEXTURE_CACHE_H

#include "dolphin/gx/GXTexture.h"

void InitTextureCache();
GXTexRegion* PreloadRegion();
void GetTextureCache(GXTexMapID map, u32 format, GXBool mipmap, GXBool* split,
                     u32* even, GXTexCacheSize* evenSize, u32* odd, GXTexCacheSize* oddSize);
void GetTlutCache(u32 id, u32* address, GXTlutSize* size);

#endif
