#ifndef GAME_DISPLAY_LIST_H
#define GAME_DISPLAY_LIST_H

#include "dolphin/gx/GXStruct.h"

extern "C" {
void GDSetArray(GXAttr attr, void* data, u8 stride);
void GDSetVtxDescv(const GXVtxDescList* list);
void GDSetVtxAttrFmtv(GXVtxFmt format, const GXVtxAttrFmtList* list);
void GDSetChanMatColor(GXChannelID channel, GXColor color);
void GDSetCurrentMtx(u32 pn, u32 t0, u32 t1, u32 t2, u32 t3, u32 t4, u32 t5, u32 t6, u32 t7);
void GXCallDisplayList(void* data, u32 length);
void DCFlushRange(void* data, u32 length);
}

struct TextureEntry;
void LoadOverrideTexture(TextureEntry* entry, GXTexMapID map, u32 value);

struct GplSection;
void DecodeGplDescriptor(GXVtxDescList* out, u32 bits);
void DecodeGplColor(const void* data, u8 format, u8* red, u8* green, u8* blue, u8* alpha);
u32 GplComponentBytes(u8 format);
u32 GplColorBytes(u8 format);
void SetupGplArrays(GplSection* section);
void SetGplDescriptor(u32 descriptor);
struct MaterialState;
void SetupGplTev(MaterialState* material);

#endif
