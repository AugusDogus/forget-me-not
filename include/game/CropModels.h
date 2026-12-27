#ifndef GAME_CROP_MODELS_H
#define GAME_CROP_MODELS_H

#include "game/ActorModel.h"

struct CropFiles {
    const char* skeleton;
    const char* geometry;
    const char* animation;
    const char* alternate;
    const char* palette;
    const char* alternatePalette;
};

struct CropModel {
    Skeleton* skeleton;
    GplResource* geometry;
    AnimationBank* animation;
    GplResource* alternate;
    TexturePalette* palette;
    TexturePalette* alternatePalette;
    u8** poses;
    u8* storage;

    void Load(const CropFiles& files, u32 count);
    void Release();
};

struct TreeModels {
    Skeleton* trees[3];
    GplResource* treeGeometry[5];
    TexturePalette* treePalettes[4];
    void Load();
    void Release();
};

struct CropModels {
    virtual ~CropModels();
    void Load();
    void Release();
    u32 ActorBytes();
    u32 VertexBytes();
    u32 TreeBytes();

    CropModel foliage[8];
    CropModel roots[8];
    TreeModels treeModels;
    struct Plots {
        GplResource* field;
        TexturePalette* fieldPalette;
        GplInstance* fieldParts[7];
        void Load();
        void Release();
    } plots;
};

#endif
