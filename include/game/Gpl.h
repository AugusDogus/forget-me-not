#ifndef GAME_GPL_H
#define GAME_GPL_H

#include "dolphin/mtx.h"

// After relocation these fields point into the original geometry palette.
struct GplAttribute {
    void* data;
    u16 count;
    u8 format;
    u8 components;
};

struct GplTexCoord : GplAttribute {
    char* texturePath;
    u32 field0C;
};

struct GplCommand {
    u8 type;
    u8 slot;
    u16 field02;
    union {
        u32 value;
        f32 amount;
    };
    void* data;
    u32 length;
};

struct GplDisplay {
    void* data;
    GplCommand* commands;
    u16 count;
};

struct GplSection {
    GplAttribute* positions;
    GplAttribute* colors;
    GplTexCoord* texCoords;
    GplAttribute* normals;
    GplDisplay* display;
    u8 texCoordCount;
};

struct GplEntry {
    GplSection* section;
    char* name;
};

struct GplAux {
    u8 data[0x18];
};

struct GeoPalette {
    u32 version;
    u32 auxSize;
    GplAux* aux;
    u32 count;
    GplEntry* entries;
};

GeoPalette* LoadGeoPalette(GeoPalette* palette);
void GplSkinBuffer(GeoPalette* palette, void** buffer, u32* size);

struct TexturePalette;
struct TextureEntry;
struct MaterialHook;
struct _GXTexObj;
struct Skin;
struct ModifierSequence;
struct GplResource {
    GeoPalette* palette;
    Skin* skin;
    TexturePalette* texture;
    void* skinBuffer;
    u32 skinSize;
    ModifierSequence* modifiers;
    bool ownPalette, ownSkin;

    void Init(GeoPalette* data);
    bool HasSkin() const;
    u32 SkinBytes() const;
    void SetSkin(Skin* data);
    GplAux* Aux() const;
    u32 Count() const;
    GplAux* Aux(u32 index) const;
    void Bind(TexturePalette* palette);
    void Bind(u32 slot, TextureEntry* entry);
    void Bind(u32 slot, TexturePalette* palette);
    void SetHook(u32 slot, MaterialHook* hook);
    void BindPreloaded(u32 slot, _GXTexObj* texture, u32 even, u32 odd);
    void BindTexture(u32 slot, TextureEntry* entry, TexturePalette* palette);
};

void CreateGplHandle(GplResource** out);
void DestroyGplHandle(GplResource** out);
void LoadGpl(GplResource** out, const char* path);
void LoadTexturedGpl(GplResource** out, const char* path);
void OpenGpl(GplResource** out, GeoPalette* palette, Skin* skin);
void CloseGpl(GplResource** out);

void CreateModifierSequence(ModifierSequence** out, GeoPalette* palette);
void LoadTexturePalette(TexturePalette** out, const char* path);
void CloseTexturePalette(TexturePalette** out);

#endif
