#include "game/Agc.h"
#include "game/Gpl.h"

#ifdef AWL_HOST
#include "game/Weather.h"
#include "wlp2/TelevisionDisplay.h"
#else
struct RoomDisplay {
    u8 field00[0x78];
    TextureEntry texture;
    u8 field80[0x24];
    u8 layers[3][0x9C];
    s32 count;
};
#endif

#ifdef AWL_HOST
#include "wlp2/RoomTelevision.h"
typedef RoomTelevision ChannelForecast;
#else
struct ChannelForecast {
    enum Region { First, Second };

    u8 field00[0x50];
    void* weather;
    void* reports;
    GplResource* model;
    u8 field5C[0x21C];
    Region region;
    s32 forecast;
};
#endif

extern "C" {
#ifndef AWL_HOST
s32 GetRegionalWeatherForecast(void*, s32);
void ConfigureAgcSprite(void*, Agc*, TexturePalette*, u8, u8, u32);
extern Agc televisionGraphics;
extern TexturePalette* televisionTextures;
extern RoomDisplay televisionDisplay;
extern const AgcKey televisionFrameKeys[];
#endif
extern const s32 lbl_3_rodata_1A0C[18] = {
    4, 4, 5, 6, 8, 7, 4, 4, 9, 14, 10, 13, 15, 12, 17, 18, 11, 16,
};

void BindTelevisionWeatherScreen(ChannelForecast* self) {
    self->forecast = GetRegionalWeatherForecast(self->weather, self->region);

    s32 slot;
    switch (self->region) {
    case ChannelForecast::First:
        slot = 0;
        break;
    case ChannelForecast::Second:
        slot = 2;
        break;
    }
    if (self->forecast == 5 || self->forecast == 16 || self->forecast == 17) {
        ++slot;
    }

#ifdef AWL_HOST
    TelevisionDisplay& televisionDisplay = TelevisionDisplay::Instance();
    televisionDisplay.count = 3;
    televisionDisplay.SetLayer(0, televisionFrameKeys.backgrounds[0]);
    televisionDisplay.SetLayer(1, televisionFrameKeys.programs[lbl_3_rodata_1A0C[self->forecast]]);
    televisionDisplay.SetLayer(2, televisionFrameKeys.programs[slot]);
#else
    televisionDisplay.count = 3;
    ConfigureAgcSprite(televisionDisplay.layers[0], &televisionGraphics, televisionTextures, televisionFrameKeys[30].root,
                televisionFrameKeys[30].group, televisionFrameKeys[30].frame);
    s32 image = lbl_3_rodata_1A0C[self->forecast];
    ConfigureAgcSprite(televisionDisplay.layers[1], &televisionGraphics, televisionTextures, televisionFrameKeys[image].root,
                televisionFrameKeys[image].group, televisionFrameKeys[image].frame);
    ConfigureAgcSprite(televisionDisplay.layers[2], &televisionGraphics, televisionTextures, televisionFrameKeys[slot].root,
                televisionFrameKeys[slot].group, televisionFrameKeys[slot].frame);
#endif
    self->model->Bind(0, &televisionDisplay.texture);
}

void BindTelevisionRightChannelScreen(ChannelForecast* self) {
#ifdef AWL_HOST
    TelevisionDisplay& televisionDisplay = TelevisionDisplay::Instance();
    televisionDisplay.count = 1;
    televisionDisplay.SetLayer(0, televisionFrameKeys.programs[19]);
#else
    televisionDisplay.count = 1;
    const AgcKey& key = televisionFrameKeys[19];
    ConfigureAgcSprite(televisionDisplay.layers[0], &televisionGraphics, televisionTextures, key.root, key.group,
                key.frame);
#endif
    self->model->Bind(0, &televisionDisplay.texture);
}
}
