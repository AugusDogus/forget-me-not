#include "game/DisplayObject.h"
#include "game/FrameEvents.h"
#include "game/Timestamp.h"
#include "game/Texture.h"

struct WindParticle;

extern "C" {
void __dl__FPv(void*);
void* PlaceGplInstanceWithTextures(GplInstance**, GplResource*, u16, u32, void*);
void InitializeGplInstance(GplInstance*, GplResource*, u16);
void SetGplInstanceTexture(GplInstance*, u32, TextureEntry*);
TextureEntry* GetTexturePaletteEntry(TexturePalette*, u32);
extern u32 lbl_803469C8;

s32 GetElapsedGameSeconds(const GameTime* start, const GameTime* end) {
    if (end == NULL) {
        end = gClock;
    }
    return end->ticks / 10U - start->ticks / 10U;
}
}

s32 Timestamp::DaysSince(const GameTime* end) const {
    if (end == NULL) {
        end = gClock;
    }
    return end->ticks / 864000U - ticks / 864000U;
}

extern "C" {
void ConfigureItemModel(GplInstance** instance, u16 model, u16 firstTexture, u16 secondTexture,
                        GplResource* resource, TexturePalette* palette) {
    if (*instance == NULL) {
        PlaceGplInstanceWithTextures(instance, NULL, 0, lbl_803469C8, NULL);
    }
    InitializeGplInstance(*instance, resource, model);
    SetGplInstanceTexture(*instance, 0, GetTexturePaletteEntry(palette, firstTexture));
    SetGplInstanceTexture(*instance, 1, GetTexturePaletteEntry(palette, secondTexture));
}

WindParticle* DestroyWindParticle(WindParticle* particle, s16 freeMemory) {
    if (particle != NULL && freeMemory > 0) {
        __dl__FPv(particle);
    }
    return particle;
}
}
