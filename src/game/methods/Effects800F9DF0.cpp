#include "game/Field.h"

// The native build shares the typed implementation with MapLamp::BeginUpdate.
#ifndef AWL_HOST
extern "C" {
u8* GetPreloadedTexture(void*, s32, s32);
void BindGplSlotPalette(s32, s32, s32);
void SetGplMaterialHook(s32, s32, s32);
void BindPreloadedGplTexture(s32, s32, void*, s32, s32);
extern void* gPreloadManager;
extern s32 mapLampShader;
extern s32 mapWindowShaderSlot1;
extern s32 mapWindowShaderSlot2;

void ApplyMapLampMaterials(u8* self) {
    void* value;
    u32 value2;
    u8* value3;
    u8* value4;
    u8* value5;

    if (Field<u8>(self, 0x58) != 0) {
        value = gPreloadManager;
        value3 = GetPreloadedTexture(value, 2, 0);
        BindPreloadedGplTexture(Field<s32>(self, 0x50), 0, value3 + 0x14, Field<s32>(value3, 0x34),
                    Field<s32>(value3, 0x38));
        value4 = GetPreloadedTexture(value, 1, 0);
        BindPreloadedGplTexture(Field<s32>(self, 0x50), 1, value4 + 0x14, Field<s32>(value4, 0x34),
                    Field<s32>(value4, 0x38));
        value5 = GetPreloadedTexture(value, 1, 2);
        BindPreloadedGplTexture(Field<s32>(self, 0x50), 2, value5 + 0x14, Field<s32>(value5, 0x34),
                    Field<s32>(value5, 0x38));
        SetGplMaterialHook(Field<s32>(self, 0x50), 0, mapLampShader);
        SetGplMaterialHook(Field<s32>(self, 0x50), 1, mapWindowShaderSlot1);
        SetGplMaterialHook(Field<s32>(self, 0x50), 2, mapWindowShaderSlot2);
        return;
    }
    value2 = Field<u32>(self, 0x54);
    if (value2 != 0U) {
        BindGplSlotPalette(Field<s32>(self, 0x50), 0, value2);
        BindGplSlotPalette(Field<s32>(self, 0x50), 1, Field<u32>(self, 0x54));
        BindGplSlotPalette(Field<s32>(self, 0x50), 2, Field<u32>(self, 0x54));
        SetGplMaterialHook(Field<s32>(self, 0x50), 0, 0);
        SetGplMaterialHook(Field<s32>(self, 0x50), 1, 0);
        SetGplMaterialHook(Field<s32>(self, 0x50), 2, 0);
    }
}
}
#endif
