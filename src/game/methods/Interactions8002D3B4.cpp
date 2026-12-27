#include "game/CharacterArchive.h"

struct CharacterModelData {
    ResourceArchive archive;
    Skeleton* skeleton;
    GplResource* geometry;
    TexturePalette* eyes;
    TexturePalette* mouth;
    TexturePalette* body;
    void* unknown;
    void* animation;
};

extern "C" {
void CloseResourceArchive(ResourceArchive*);
void CloseGplResource(GplResource**);
extern CharacterModelData characterModelData[76];

void ReleaseChapterCharacterModel(s32 character) {
    CharacterModelData& model = characterModelData[character];
    model.skeleton = NULL;
    CloseGplResource(&model.geometry);
    model.geometry = NULL;
    model.eyes = NULL;
    model.mouth = NULL;
    model.body = NULL;
    model.unknown = NULL;
    model.animation = NULL;
    CloseResourceArchive(&model.archive);
}
}
