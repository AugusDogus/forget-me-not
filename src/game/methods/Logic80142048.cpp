#include "game/Field.h"
#include "game/FileManager.h"
#include "game/Gpl.h"
#include "game/Virtual.h"

extern "C" {
void SetWeatherParticleCounts(void*, u32, u32, f32, s32);
u32 GetSnowflakeCount(void*, s32);

void ConfigureSnowflakeCounts(u8* self, const void* settings) {
    u32 first = GetSnowflakeCount(self, Field<s32>(settings, 0));
    u32 second = GetSnowflakeCount(self, Field<s32>(settings, 4));
    SetWeatherParticleCounts(self + 0x18, first, second, Field<f32>(settings, 8), Field<s32>(settings, 0xC));
}

extern void* backgroundStarFile;
extern void* seasonalStarFile;
extern Polymorphic<4>* backgroundStarTree;
extern Polymorphic<4>* lbl_8034941C;
extern TexturePalette* starTexturePalette;
extern u8* starTextures;
extern u8* starPointSizes;

void ReleaseStarResources() {
    delete backgroundStarTree;
    delete lbl_8034941C;
    if (backgroundStarFile) {
        gFiles->Release(backgroundStarFile);
        backgroundStarFile = NULL;
    }
    if (seasonalStarFile) {
        gFiles->Release(seasonalStarFile);
        seasonalStarFile = NULL;
    }
    CloseTexturePalette(&starTexturePalette);
    delete[] starTextures;
    delete[] starPointSizes;
}
}

struct SelectionEntry {
    u16 first;
    u16 second;
    s32 id;
};

extern "C" {
extern const SelectionEntry recordPlayerCatalog[];

u16 GetSelectedRecordSong(const void* const* self) {
    s32 index = Field<s32>(*self, 4);
    if (index == -1) {
        return 0xFFFF;
    }
    return recordPlayerCatalog[index].second;
}

s32 GetRecordIdByIndex(s32 index) {
    if (index == -1) {
        return 0;
    }
    return recordPlayerCatalog[index].id;
}
}

extern "C" s32 ReadMoveCommandActionId(const void* self, s32 kind) {
    const u8* data = Field<const u8*>(Field<void*>(self, 4), 4);
    u8 id = kind == 1 ? data[3] : data[2];
    s32 result = -1;
    if (id != 0xFF) {
        result = id;
    }
    return result;
}

extern "C" s32 ReadTargetCommandActionId(const void* self, s32 kind) {
    const u8* data = Field<const u8*>(Field<void*>(self, 4), 4);
    bool missing = kind == 1 || data[1] == 0xFF;
    if (missing) {
        return -1;
    }
    return data[1];
}
