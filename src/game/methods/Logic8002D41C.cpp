#include "game/CharacterArchive.h"

struct CharacterResources {
    Skeleton* skeleton;
    ActorModel* model;
    GplResource* geometry;
    TexturePalette* base;
    TexturePalette* eyes;
    TexturePalette* mouth;
    TexturePalette* extra;
    FrameArchive* animation;
    u32 field20;
#ifdef AWL_HOST
    GplInstance* field24;
#else
    u32 field24;
#endif

    void SetFace(const ArchiveSlot44& source) {
        eyes = source.eyes;
        mouth = source.mouth;
        extra = source.extra;
        animation = source.animation;
    }

    void SetModel(const ArchiveSlot44& source) {
        skeleton = source.skeleton;
        geometry = source.geometry;
        base = source.base;
        SetFace(source);
    }

    void SetSkin(const ArchiveSlot34& source) {
        skeleton = source.skeleton;
        geometry = source.geometry;
    }

    void Bind(u32 slot, TexturePalette* palette, u32 index = 0) {
        model->geometry->Bind(slot, palette->Entry(index));
    }

    void SetDefault(s32 character) {
        switch (character) {
        case 0:
            field24 = 0;
            break;
        default:
            field24 = 0;
            break;
        }
    }
};

// Resource archives and their registration records form one BSS pool.
#ifdef AWL_HOST
// These are the slots populated by LoadCharacterDesignData, shared with
// the character, pet, and variant loaders.
extern "C" {
extern ArchiveSlot44 characterModelData[76];
extern ArchiveSlot44 lbl_802EC910[5];
extern ArchiveSlot44 wildAnimalModels[5];
extern ArchiveSlot34 animalModelSlots[11];
extern ArchiveSlot44 lbl_802ECE3C[22];
}
static ArchiveSlot44 (&characters)[76] = characterModelData;
static ArchiveSlot44 (&firstGroup)[5] = lbl_802EC910;
static ArchiveSlot44 (&secondGroup)[5] = wildAnimalModels;
static ArchiveSlot34 (&models)[11] = animalModelSlots;
static ArchiveSlot44 (&extraModels)[22] = lbl_802ECE3C;
#else
static ArchiveSlot44 characters[76];
static ArchiveSlot44 firstGroup[5];
static ArchiveSlot44 secondGroup[5];
static ArchiveSlot34 models[11];
static TexturePalette* texturePalettes[3][3];
static ArchiveSlot44 extraModels[22];
#endif

extern "C" {
CharacterResources* AssignPetPalettes(CharacterResources*, s32, s32);

void CreateCharacterModel(CharacterResources* self, s32 character, void* storage) {
    switch (character) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 0xA:
    case 0xB:
    case 0xC:
    case 0xD:
    case 0xE:
    case 0xF:
    case 0x10:
    case 0x11:
    case 0x12:
    case 0x13:
    case 0x14:
    case 0x15:
    case 0x16:
    case 0x17:
    case 0x18:
    case 0x19:
    case 0x1A:
    case 0x1B:
    case 0x1C:
    case 0x1D:
    case 0x1E:
    case 0x1F:
    case 0x20:
    case 0x21:
    case 0x22:
    case 0x23:
    case 0x24:
    case 0x25:
        self->SetModel(characters[character]);
        CreateModel(&self->model, self->skeleton, self->geometry, NULL);
        self->Bind(0xFF, self->base);
        self->Bind(0, self->eyes);
        self->Bind(1, self->mouth);
        self->Bind(2, self->base, 1);
        break;
    case 0x26:
        self->SetModel(characters[character]);
        CreateModel(&self->model, self->skeleton, self->geometry, NULL);
        self->Bind(0xFF, self->base);
        self->Bind(0, self->eyes);
        self->Bind(1, self->mouth);
        self->Bind(2, self->mouth);
        break;
    case 0x27:
        self->SetSkin(models[9]);
        goto createPair;
    case 0x28:
        self->SetSkin(models[10]);
    createPair:
        CreateSkinnedModel(&self->model, self->skeleton, self->geometry, storage);
        self->SetDefault(character);
        AssignPetPalettes(self, character, 0);
        self->Bind(2, self->base);
        self->Bind(0, self->eyes);
        return;
    case 0x29:
    case 0x2A:
    case 0x2B:
        self->SetSkin(models[6]);
        CreateSkinnedModel(&self->model, self->skeleton, self->geometry, storage);
        self->SetDefault(character);
        AssignPetPalettes(self, character, 0);
        self->model->SetTexture(0xFF, self->base->Entry(0));
        self->model->SetTexture(0, self->eyes->Entry(0));
        self->model->SetTexture(1, self->mouth->Entry(0));
        return;
    case 0x2C:
        self->SetModel(secondGroup[0]);
        goto createAnimal;
    case 0x2D:
        self->SetModel(secondGroup[1]);
        goto createAnimal;
    case 0x2E:
        self->SetModel(secondGroup[2]);
        goto createAnimal;
    case 0x2F:
        self->SetModel(secondGroup[4]);
        goto createAnimal;
    case 0x30:
        self->SetModel(secondGroup[3]);
    createAnimal:
        CreateModel(&self->model, self->skeleton, self->geometry, NULL);
        self->Bind(0xFF, self->base);
        self->Bind(0, self->eyes);
        break;
    }
    self->SetDefault(character);
}

void CreateAlternateCharacterModel(CharacterResources* self, s32 variant) {
    self->skeleton = extraModels[variant].skeleton;
    self->geometry = extraModels[variant].geometry;
    self->base = extraModels[variant].base;
    switch (variant) {
    case 0:
    case 1:
        self->SetFace(characters[3]);
        break;
    case 2:
    case 3:
        self->SetFace(characters[4]);
        break;
    case 4:
    case 5:
        self->SetFace(characters[2]);
        break;
    case 6:
        self->SetFace(characters[8]);
        break;
    case 7:
        self->SetFace(characters[9]);
        break;
    case 8:
        self->SetFace(characters[20]);
        break;
    case 9:
        self->SetFace(characters[20]);
        break;
    case 0xA:
        self->SetFace(characters[5]);
        break;
    case 0xB:
        self->SetFace(characters[27]);
        break;
    case 0xC:
        self->SetFace(characters[31]);
        break;
    case 0xD:
    case 0xE:
    case 0xF:
    case 0x10:
    case 0x11:
    case 0x12:
    case 0x13:
    case 0x14:
    case 0x15:
        self->SetFace(characters[1]);
        break;
    }
    self->field24 = 0;
    CreateModel(&self->model, self->skeleton, self->geometry, NULL);
    self->Bind(0xFF, self->base);
    self->Bind(0, self->eyes);
    self->Bind(1, self->mouth);
    self->Bind(2, self->base, 1);
    switch (variant) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 0xD:
    case 0xE:
    case 0xF:
    case 0x10:
    case 0x11:
    case 0x12:
    case 0x13:
    case 0x14:
    case 0x15:
        self->Bind(3, self->base, 2);
        break;
    }
}

void CreatePoultryModel(CharacterResources* self, s32 variant, void* storage) {
    switch (variant) {
    case 0:
        self->SetModel(firstGroup[0]);
        break;
    case 1:
        self->SetModel(firstGroup[1]);
        break;
    case 2:
        self->SetModel(firstGroup[2]);
        break;
    case 3:
        self->SetModel(firstGroup[4]);
        break;
    case 4:
        self->SetModel(firstGroup[3]);
        break;
    }
    CreateSkinnedModel(&self->model, self->skeleton, self->geometry, storage);
    self->Bind(0xFF, self->base);
    self->Bind(0, self->eyes);
    self->field24 = 0;
}
}
