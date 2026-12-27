#include "game/CharacterArchive.h"
#include "game/LoadQueue.h"

struct CharacterPath {
    const char* path;
    u8 flag;
};

enum AnimalModelId { Goat2 = 0x1A, Dog0 = 0x27, Dog1 = 0x28 };

enum AnimalModelSlot { Goat1Slot = 7, Goat2Slot = 8, Dog0Slot = 9, Dog1Slot = 10 };

extern "C" {
extern ArchiveSlot34 animalModelSlots[11];
extern const CharacterPath lbl_8024A5E4[2];
extern const CharacterPath lbl_8024A5F4[2];
FrameArchive* RelocateFrameArchive(void*);
}

static inline void CacheCharacter(const char* name, const char* source) {
    FileManager* files = FileManager::Instance();
    LoadQueue* queue = LoadQueue::Instance();
    if (source == NULL) {
        source = name;
    }
    if (files->Locate(name) == FileManager::Aram) {
        queue->Reset();
        queue->Cache(name, source);
        queue->Wait();
    }
}

static inline void LoadAnimalModel(AnimalModelSlot index, const CharacterPath* info) {
    CacheCharacter(info->path, NULL);
    animalModelSlots[index].archive.Load(info->path);
    animalModelSlots[index].skeleton = UnpackSkeleton(animalModelSlots[index].archive.At(1));
    OpenGpl(&animalModelSlots[index].geometry,
            static_cast<GeoPalette*>(animalModelSlots[index].archive.At(2)),
            static_cast<Skin*>(animalModelSlots[index].archive.At(3)));
    if (animalModelSlots[index].archive.Size(4) != 0) {
        animalModelSlots[index].animation = RelocateFrameArchive(animalModelSlots[index].archive.At(4));
    } else {
        animalModelSlots[index].animation = NULL;
    }
}

static inline void CloseCharacterModel(AnimalModelSlot index) {
    animalModelSlots[index].skeleton = NULL;
    CloseGpl(&animalModelSlots[index].geometry);
    animalModelSlots[index].geometry = NULL;
    animalModelSlots[index].animation = NULL;
    animalModelSlots[index].archive.Close();
}

// The original loaders rely on their callers selecting a supported model.
// Host builds also reject invalid IDs before indexing either array.
extern "C" {
void LoadGoatModel(s32 character) {
    AnimalModelSlot index;
    switch (character) {
#ifdef AWL_HOST
    case 0x19:
        index = Goat1Slot;
        break;
#endif
    case Goat2:
        index = Goat2Slot;
        break;
#ifndef __MWERKS__
    default:
        return;
#endif
    }
    LoadAnimalModel(index, &lbl_8024A5E4[index - Goat1Slot]);
}

void LoadDogModel(s32 character) {
    AnimalModelSlot index;
    switch (character) {
    case Dog0:
        index = Dog0Slot;
        break;
    case Dog1:
        index = Dog1Slot;
        break;
#ifndef __MWERKS__
    default:
        return;
#endif
    }
    LoadAnimalModel(index, &lbl_8024A5F4[index - Dog0Slot]);
}

// Visitor releases only the dog it loaded and retained as its character ID.
void ReleaseDogModel(s32 character) {
    AnimalModelSlot index;
    switch (character) {
    case Dog0:
        index = Dog0Slot;
        break;
    case Dog1:
        index = Dog1Slot;
        break;
#ifndef __MWERKS__
    default:
        return;
#endif
    }
    CloseCharacterModel(index);
}
}
