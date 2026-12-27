#include "game/CharacterArchive.h"
#include "game/LoadQueue.h"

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

extern "C" {
extern const char* const lbl_8024A6BC[3][3];
extern const char* const lbl_8034A108[2];
extern TexturePalette* catPalettes[3][3];
extern ArchiveSlot30 dogPaletteArchives[2];

void LoadCatPalettes(s32 character) {
    s32 index;
    switch (character) {
    default:
        return;
    case 0x29:
        index = 0;
        break;
    case 0x2A:
        index = 1;
        break;
    case 0x2B:
        index = 2;
        break;
    }
    const char* const* paths = lbl_8024A6BC[index];
    TexturePalette** palettes = catPalettes[index];
    LoadTexturePalette(&palettes[0], paths[0]);
    LoadTexturePalette(&palettes[1], paths[1]);
    LoadTexturePalette(&palettes[2], paths[2]);
}

void ReleaseCatPalettes(s32 character) {
    s32 index;
    switch (character) {
    default:
        return;
    case 0x29:
        index = 0;
        break;
    case 0x2A:
        index = 1;
        break;
    case 0x2B:
        index = 2;
        break;
    }
    TexturePalette** palettes = catPalettes[index];
    CloseTexturePalette(&palettes[0]);
    palettes[0] = NULL;
    CloseTexturePalette(&palettes[1]);
    palettes[1] = NULL;
    CloseTexturePalette(&palettes[2]);
    palettes[2] = NULL;
}

void LoadDogPalettes(s32 character) {
    s32 index = character - 0x27;
    CacheCharacter(lbl_8034A108[index], NULL);
    dogPaletteArchives[index].archive.Load(lbl_8034A108[index]);
    dogPaletteArchives[index].first =
        static_cast<TexturePalette*>(dogPaletteArchives[index].archive.At(1))->Unpack();
    dogPaletteArchives[index].second =
        static_cast<TexturePalette*>(dogPaletteArchives[index].archive.At(2))->Unpack();
}
}
