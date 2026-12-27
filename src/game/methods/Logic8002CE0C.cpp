#include "game/CharacterArchive.h"

struct CharacterResources {
    Skeleton* skeleton;
    void* animation;
    GplResource* geometry;
    TexturePalette* first;
    TexturePalette* second;
    TexturePalette* third;
};

extern "C" {
void* UnpackAnimationBank(void*);
extern ArchiveSlot34 animalModelSlots[11];
extern ArchiveSlot30 dogPaletteArchives[2];
extern ArchiveSlot fishModelResources;
extern const char* fishArchivePaths[];
extern TexturePalette* catPalettes[3][3];
}

static inline void CloseCharacterModel(s32 index) {
    animalModelSlots[index].skeleton = NULL;
    CloseGpl(&animalModelSlots[index].geometry);
    animalModelSlots[index].geometry = NULL;
    animalModelSlots[index].animation = NULL;
    animalModelSlots[index].archive.Close();
}

extern "C" {
void ReleaseAllDogModels() {
    CloseCharacterModel(9);
    CloseCharacterModel(10);
}

void ReleaseDogPalettes(s32 character) {
    s32 index = character - 0x27;
    dogPaletteArchives[index].archive.Close();
    dogPaletteArchives[index].first = NULL;
    dogPaletteArchives[index].second = NULL;
}

void* LoadFishModelResources(s32 index) {
    ArchiveSlot* resources = &fishModelResources;
    resources->archive.Load(fishArchivePaths[index]);
    resources->skeleton = UnpackSkeleton(resources->archive.At(1));
    Skin* skin;
    if (resources->archive.Size(5) == 0) {
        skin = NULL;
    } else {
        skin = static_cast<Skin*>(resources->archive.At(5));
    }
    OpenGpl(&resources->geometry, static_cast<GeoPalette*>(resources->archive.At(2)), skin);
    resources->palette = static_cast<TexturePalette*>(resources->archive.At(3))->Unpack();
    resources->animations = static_cast<AnimationBank*>(resources->archive.At(4));
    return UnpackAnimationBank(resources->animations);
}

void ReleaseFishModelResources() {
    fishModelResources.skeleton = NULL;
    CloseGpl(&fishModelResources.geometry);
    fishModelResources.geometry = NULL;
    fishModelResources.palette = NULL;
    fishModelResources.animations = NULL;
    fishModelResources.archive.Close();
}

CharacterResources* AssignPetPalettes(CharacterResources* self, s32 character) {
    switch (character) {
    case 0x27:
        self->first = dogPaletteArchives[0].first;
        self->second = dogPaletteArchives[0].second;
        break;
    case 0x28:
        self->first = dogPaletteArchives[1].first;
        self->second = dogPaletteArchives[1].second;
        break;
    case 0x29:
        self->first = catPalettes[0][0];
        self->second = catPalettes[0][1];
        self->third = catPalettes[0][2];
        break;
    case 0x2A:
        self->first = catPalettes[1][0];
        self->second = catPalettes[1][1];
        self->third = catPalettes[1][2];
        break;
    case 0x2B:
        self->first = catPalettes[2][0];
        self->second = catPalettes[2][1];
        self->third = catPalettes[2][2];
        break;
    }
    return self;
}
}
