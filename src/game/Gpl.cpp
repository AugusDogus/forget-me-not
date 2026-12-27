#include "game/Gpl.h"
#include "game/Debug.h"
#include "game/DisplayCache.h"
#include "game/Texture.h"
#include "dolphin/os.h"
#include "charPipeline/SKNControl.h"

static char handleName[] = "GEOCreateHandle";

static inline void ReleaseHandle(GplResource** out) {
    if (*out) {
        if ((*out)->texture) {
            CloseTexturePalette(&(*out)->texture);
        }
        if ((*out)->modifiers) {
            DisplayFree((*out)->modifiers);
        }
        if ((*out)->skin && (*out)->ownSkin) {
            ReleaseDisplayFile((*out)->skin);
        }
        if ((*out)->palette && (*out)->ownPalette) {
            ReleaseDisplayFile((*out)->palette);
        }
        DisplayFree(*out);
        *out = 0;
    }
}

void DestroyGplHandle(GplResource** out) {
    ReleaseHandle(out);
}

void CloseGpl(GplResource** out) {
    ReleaseHandle(out);
}

static inline void AllocateGpl(GplResource** out) {
    *out = static_cast<GplResource*>(DisplayAlloc(sizeof(GplResource), handleName));
    (*out)->palette = 0;
    (*out)->skin = 0;
    (*out)->modifiers = 0;
    (*out)->texture = 0;
    (*out)->ownPalette = false;
    (*out)->ownSkin = false;
}

void CreateGplHandle(GplResource** out) {
    AllocateGpl(out);
}

static inline void LoadFiles(GplResource** out, const char* path) {
    AllocateGpl(out);
    GeoPalette* data = static_cast<GeoPalette*>(LoadDisplayFile(path));
    LoadGeoPalette(data);
    (*out)->Init(data);
    (*out)->ownPalette = true;
    if ((*out)->HasSkin()) {
        char name[256];
        CopyDisplayName(name, path);
        char* dot = FindDisplayChar(name, '.');
        dot[1] = 's';
        dot[2] = 'k';
        dot[3] = 'n';
        Skin* skin = static_cast<Skin*>(LoadDisplayFile(name));
        LoadSkin(skin);
        (*out)->SetSkin(skin);
        (*out)->ownSkin = true;
    }
}

void LoadGpl(GplResource** out, const char* path) {
    LoadFiles(out, path);
}

void LoadTexturedGpl(GplResource** out, const char* path) {
    GplSection* section;
    LoadFiles(out, path);
    for (u32 i = 0; i < (*out)->palette->count; ++i) {
        section = (*out)->palette->entries[i].section;
        if (section->texCoords) {
            for (u32 j = 0; j < section->texCoordCount; ++j) {
                char* name = section->texCoords[j].texturePath;
                if (name) {
                    if (!(*out)->texture) {
                        LoadTexturePalette(&(*out)->texture, name);
                    }
                    (*out)->Bind((*out)->texture);
                }
            }
        }
    }
}

void OpenGpl(GplResource** out, GeoPalette* palette, Skin* skin) {
    AllocateGpl(out);
    LoadGeoPalette(palette);
    (*out)->Init(palette);
    (*out)->ownPalette = false;
    if (skin) {
        LoadSkin(skin);
        (*out)->SetSkin(skin);
        (*out)->ownSkin = false;
    }
}

void GplResource::Init(GeoPalette* data) {
    palette = data;
    CreateModifierSequence(&modifiers, palette);
}

bool GplResource::HasSkin() const {
    void* buffer;
    u32 size;
    GplSkinBuffer(palette, &buffer, &size);
    return buffer != 0;
}

void GplResource::SetSkin(Skin* data) {
    void* buffer;
    u32 size;
    GplSkinBuffer(palette, &buffer, &size);
    if (buffer) {
        skinBuffer = buffer;
        skinSize = size;
        skin = data;
    }
}

template <class T> static inline void Relocate(T*& field, void* base) {
    field = reinterpret_cast<T*>(reinterpret_cast<unsigned long>(field) +
                                 reinterpret_cast<unsigned long>(base));
}

template <class T> static inline void RelocateOptional(T*& field, void* base) {
    if (field) {
        Relocate(field, base);
    }
}

template <class T> static inline T* Offset(void* base, T* field) {
    return reinterpret_cast<T*>(reinterpret_cast<u8*>(base) + reinterpret_cast<unsigned long>(field));
}

GeoPalette* LoadGeoPalette(GeoPalette* palette) {
    GplSection* section;
    if (palette->version == 0xFFFFFFFF) {
        return palette;
    }
    if (palette->version != 0x005BBC61) {
        // The retail diagnostic omits the first format argument.
#ifdef __MWERKS__
        OSReport("LoadGeoPalette: Incompatible version number %d, since\n");
#else
        OSReport("LoadGeoPalette: Incompatible version number %d, since\n", int(palette->version));
#endif
        OSReport("                the library version number is %d.\n", 0x005BBC61);
        GameDebugReport("geoPalette.cpp", 313, "");
    }
    palette->version = 0xFFFFFFFF;
    if (palette->auxSize) {
        RelocateOptional(palette->aux, palette);
    }
    Relocate(palette->entries, palette);
    for (u16 i = 0; i < palette->count; ++i) {
        palette->entries[i].section = Offset(palette, palette->entries[i].section);
        palette->entries[i].name = Offset(palette, palette->entries[i].name);

        // Nested offsets use the section base, including command payloads.
        section = palette->entries[i].section;
        if (section->positions) {
            Relocate(section->positions, section);
            RelocateOptional(section->positions->data, section);
        }
        if (section->colors) {
            Relocate(section->colors, section);
            RelocateOptional(section->colors->data, section);
        }
        if (section->texCoords) {
            Relocate(section->texCoords, section);
            for (u16 j = 0; j < section->texCoordCount; ++j) {
                if (section->texCoords[j].data) {
                    section->texCoords[j].data = Offset(section, section->texCoords[j].data);
                }
                if (section->texCoords[j].texturePath) {
                    section->texCoords[j].texturePath = Offset(section, section->texCoords[j].texturePath);
                }
            }
        }
        if (section->normals) {
            Relocate(section->normals, section);
            RelocateOptional(section->normals->data, section);
        }
        if (section->display) {
            Relocate(section->display, section);
            RelocateOptional(section->display->data, section);
            RelocateOptional(section->display->commands, section);
            for (u16 j = 0; j < section->display->count; ++j) {
                if (section->display->commands[j].data) {
                    section->display->commands[j].data = Offset(section, section->display->commands[j].data);
                }
            }
        }
    }
    return palette;
}

GplAux* GplResource::Aux() const {
    return palette->aux;
}

u32 GplResource::Count() const {
    return palette->count;
}

GplAux* GplResource::Aux(u32 index) const {
    if (palette->auxSize == 0) {
        return 0;
    } else {
        return palette->aux + index;
    }
}

void GplSkinBuffer(GeoPalette* palette, void** buffer, u32* size) {
    u32 count;
    GplSection* section;
    count = palette->count;
    for (u16 i = 0; i < count; ++i) {
        section = palette->entries[i].section;
        if (section->positions && section->positions->components == 6) {
            *buffer = section->positions->data;
            *size = (section->positions->count * 12 + 31) & ~31;
            return;
        }
    }
    *buffer = 0;
    *size = 0;
}

void LoadTexturePalette(TexturePalette** out, const char* path) {
    *out = static_cast<TexturePalette*>(LoadDisplayFile(path));
    (*out)->Unpack();
}

void CloseTexturePalette(TexturePalette** out) {
    if (*out) {
        ReleaseDisplayFile(*out);
        *out = 0;
    }
}
