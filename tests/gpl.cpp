#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <map>
#include <memory>
#include <set>
#include <string>

#include "disc.h"
#include "game/DisplayList.h"
#include "game/GplModifier.h"
#include "game/TevSetup.h"

u32 checkSection(GplResource* resource, u16 index, TexturePalette* textures);
void checkSkeletons();
void checkSkins();
void checkModelLogic();
void checkDisplay();
void checkFarm(bool retail);

#if __SIZEOF_POINTER__ == 4
static_assert(sizeof(GeoPalette) == 0x14 && sizeof(GplResource) == 0x1C, "GPL headers");
static_assert(sizeof(GplCommand) == 16 && sizeof(GplTexCoord) == 16, "GPL arrays");
static_assert(sizeof(TextureHeader) == 36 && sizeof(TextureClut) == 12, "TPL headers");
#endif

static u32 readWord() {
    u32 value;
    assert(std::fread(&value, sizeof(value), 1, stdin) == 1);
    return value;
}

using Key = std::pair<u32, std::string>;
using Palettes = std::map<Key, std::unique_ptr<u8[]>>;

static Key readKey() {
    u32 archive = readWord();
    u32 length = readWord();
    assert(length && length < 256);
    std::string name(length, ' ');
    assert(std::fread(&name[0], 1, length, stdin) == length);
    return {archive, name};
}

// The stream contains host-width offsets and separately computed targets.
// Relocating twice catches loaders which add the base to the same field again.
template <typename T> static std::unique_ptr<u8[]> readPalette(const Key& key, T* (*unpack)(T*)) {
    u32 size = readWord();
    u32 count = readWord();
    std::unique_ptr<u8[]> image(new u8[size]);
    assert(std::fread(image.get(), 1, size, stdin) == size);
    if (!key.first && (key.second == "farm.gpl" || key.second == "farm.tpl")) {
        addFile(key.second.c_str(), image.get(), size);
    }
    T* palette = reinterpret_cast<T*>(image.get());
    assert(unpack(palette) == palette && palette->version == 0xFFFFFFFF);
    assert(unpack(palette) == palette);
    for (u32 i = 0; i < count; ++i) {
        u32 field = readWord();
        u32 target = readWord();
        assert(field + sizeof(void*) <= size && target < size);
        void* actual;
        std::memcpy(&actual, image.get() + field, sizeof(actual));
        assert(actual == (target ? image.get() + target : nullptr));
    }
    return image;
}

static Palettes readTextures() {
    Palettes textures;
    std::set<TextureHeader*> headers;
    std::set<TextureClut*> cluts;
    unsigned total = readWord();
    unsigned entries = 0;
    for (u32 i = 0; i < total; ++i) {
        Key path = readKey();
        auto image = readPalette<TexturePalette>(path, [](TexturePalette* p) { return p->Unpack(); });
        auto palette = reinterpret_cast<TexturePalette*>(image.get());
        for (u32 j = 0; j < palette->Count(); ++j) {
            TextureEntry* entry = palette->Entry(j);
            assert(entry->image && entry->image->unpacked);
            headers.insert(entry->image);
            if (entry->clut) {
                assert(entry->clut->unpacked);
                cluts.insert(entry->clut);
            }
        }
        entries += palette->Count();
        assert(textures.emplace(path, std::move(image)).second);
    }
    assert(total == 787 && entries == 15272 && headers.size() == 8593 && cluts.size() == 2);
    std::printf("Verified %u TPL files and %u entries sharing %zu image headers\n", total, entries, headers.size());
    return textures;
}

static TexturePalette* lookup(const Palettes& textures, u32 archive, GeoPalette* palette) {
    const char* name = nullptr;
    for (u32 i = 0; i < palette->count; ++i) {
        GplSection* section = palette->entries[i].section;
        for (u32 j = 0; section->texCoords && j < section->texCoordCount; ++j) {
            const char* path = section->texCoords[j].texturePath;
            if (path) {
                assert(!name || !std::strcmp(name, path));
                name = path;
            }
        }
    }
    if (!name) {
        return nullptr;
    }
    auto file = textures.find({archive, name});
    if (file == textures.end()) {
        return nullptr; // Other models use palettes selected by game logic.
    }
    return reinterpret_cast<TexturePalette*>(file->second.get());
}

static void checkPalettes() {
    assert(readWord() == sizeof(void*));
    Palettes textures = readTextures();
    unsigned files = readWord();
    unsigned sections = 0, skinned = 0, commands = 0, lists = 0;
    unsigned paired = 0, bindings = 0;
    for (u32 file = 0; file < files; ++file) {
        Key key = readKey();
        auto image = readPalette(key, LoadGeoPalette);
        GeoPalette* palette = reinterpret_cast<GeoPalette*>(image.get());
        TexturePalette* texture = lookup(textures, key.first, palette);
        GplResource* resource;
        OpenGpl(&resource, palette, nullptr);
        if (texture) {
            ++paired;
            resource->Bind(texture);
        }
        sections += resource->Count();
        void* vertices = nullptr;
        u32 size = 0;
        for (u32 i = 0; i < resource->Count(); ++i) {
            bindings += checkSection(resource, i, texture);
            GplEntry& entry = palette->entries[i];
            assert(entry.name && *entry.name);
            GplSection* section = entry.section;
            if (section->positions && section->positions->components == 6) {
                ++skinned;
                if (!vertices) {
                    vertices = section->positions->data;
                    size = (section->positions->count * 12 + 31) & ~31;
                }
            }
            GplDisplay* display = section->display;
            commands += display->count;
            for (u16 j = 0; j < display->count; ++j) {
                if (display->commands[j].data) {
                    ++lists;
                }
            }
        }
        void* selected;
        u32 bytes;
        GplSkinBuffer(palette, &selected, &bytes);
        assert(selected == vertices && bytes == size && resource->HasSkin() == (vertices != nullptr));
        assert(resource->SkinBytes() == bytes);
        CloseGpl(&resource);
        assert(!resource);
    }
    assert(std::fgetc(stdin) == EOF && std::feof(stdin) && files == 292 && sections == 1559 && skinned == 161);
    assert(commands == 5430 && lists == 2337);
    assert(paired == 50 && bindings == 342);
    std::printf("Verified %u bindings on %u models with directly named palettes\n", bindings, paired);
    std::printf("Verified %u GPL files, %u sections and %u display commands\n", files, sections, commands);
}

int main(int argc, char** argv) {
    if (argc == 2 && !std::strcmp(argv[1], "--pointer-size")) {
        std::printf("%zu\n", sizeof(void*));
        return 0;
    }
    if (argc == 2 && !std::strcmp(argv[1], "--skeletons")) {
        checkSkeletons();
        return 0;
    }
    if (argc == 2 && !std::strcmp(argv[1], "--skins")) {
        checkSkins();
        return 0;
    }
    checkModelLogic();
    checkDisplay();
    if (argc == 2 && !std::strcmp(argv[1], "--disc")) {
        checkPalettes();
        checkFarm(true);
        return 0;
    }
    assert(argc == 1);
    checkFarm(false);
    GeoPalette empty = {0x005BBC61, 0, nullptr, 0, nullptr};
    assert(LoadGeoPalette(&empty) == &empty && empty.version == 0xFFFFFFFF);
    GplResource resource = {};
    resource.palette = &empty;
    assert(resource.Count() == 0 && !resource.HasSkin() && !resource.Aux(0));
}
