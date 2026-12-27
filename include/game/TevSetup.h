#ifndef GAME_TEV_SETUP_H
#define GAME_TEV_SETUP_H

#include "dolphin/gx/GXStruct.h"

struct MaterialState;

struct TevSetup {
    struct Order {
        GXTexCoordID coord;
        GXTexMapID texture;
        GXChannelID channel;
    };

    explicit TevSetup(bool displayList);
    void Append(GXTexCoordID coord, GXTexMapID texture, GXChannelID channel);
    GXTevStageID Stage() const;
    void SetStage(u32 index);
    GXTexCoordID Coord();
    GXTexMapID Texture();
    u32 Matrix();
    GXTevRegID Register();
    GXChannelID Color();
    void Apply();
    void AddMaterial(MaterialState* material);

    Order orders[16];
    u32 count;
    u32 fieldC4;
    u32 coordCount, channelCount;
    u32 textureCount, matrixCount, registerCount;
    bool displayList;
};

void SetStageSwap(GXTevStageID stage, GXTevSwapSel raster, GXTevSwapSel texture);

void SetMaterialStage(GXTevStageID stage, int mode);
void ResetTexCoordScales();
void SetTexCoordScale(GXTexCoordID coord, u16 width, u16 height);
void RestoreTexCoordScales();

#endif
