#include "game/Gpl.h"
#include "game/Memory.h"
#include "game/Texture.h"
#include "wlp1/SaveSlot.h"

struct SaveCardArtwork {
    char title[32];
    char chapter[32];
    u8 banner[0xC00];
    u8 bannerPalette[0x200];
    u8 icons[3][0x400];
    u8 iconPalette[0x200];
};

extern "C" {
char* strcpy(char*, const char*);
void* memcpy(void*, const void*, size_t);
extern const char* lbl_2_data_44F0;
extern const char* lbl_2_data_44B0[];

static inline void SetCardIcons(MemoryCards::Status& status) {
    status.iconFormat = 0;
    status.iconSpeed = 0;
    status.commentAddr = 4;
    status.iconAddr = 0x44;
    status.bannerFormat = (status.bannerFormat & ~3) | 1;
    status.bannerFormat = (status.bannerFormat & ~4) | 4;
    for (int i = 0; i < 3; ++i) {
        status.iconFormat = (status.iconFormat & ~(3 << (2 * i))) | (1 << (2 * i));
        status.iconSpeed = (status.iconSpeed & ~(3 << (2 * i))) | (2 << (2 * i));
    }
}

s32 BuildSaveCardArtwork(SaveDataManager* self, u32 chapter) {
    TexturePalette* palette;
    SaveCardArtwork artwork;

    strcpy(artwork.title, lbl_2_data_44F0);
    strcpy(artwork.chapter, lbl_2_data_44B0[chapter]);
    LoadTexturePalette(&palette, "banner_card.tpl");
    TextureEntry* texture = palette->Entry(0);
    memcpy(artwork.banner, texture->image->data, sizeof(artwork.banner));
    memcpy(artwork.bannerPalette, texture->clut->data, sizeof(artwork.bannerPalette));
    CloseTexturePalette(&palette);

    LoadTexturePalette(&palette, "card_icon.tpl");
    for (u32 i = 0; i < 3; ++i) {
        texture = palette->Entry(i);
        memcpy(artwork.icons[i], texture->image->data, sizeof(artwork.icons[i]));
    }
    memcpy(artwork.iconPalette, texture->clut->data, sizeof(artwork.iconPalette));
    CloseTexturePalette(&palette);
    memcpy(self->buffer + 4, &artwork, sizeof(artwork));

    SetCardIcons(self->cardStatus);
    return 1;
}
}
