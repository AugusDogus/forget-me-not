#ifndef GAME_GPL_MODIFIER_H
#define GAME_GPL_MODIFIER_H

#include "game/DisplayCache.h"
#include "game/Gpl.h"
#include "game/Texture.h"

struct DisplayList {
    u32* words;
    u32 length;

    void Build(GplCommand* command, DisplayArena* arena);
};

struct MaterialHook {
    virtual ~MaterialHook() {}
    virtual void Begin() = 0;
    virtual void End() = 0;
};

struct GplModifier {
    GplCommand* command;
    TextureEntry* texture;
    DisplayList list;
    MaterialHook* hook;
};

struct SectionModifiers {
    DisplayList setup;
    u32 count;
    GplModifier* items;

    void Build(GplSection* section, DisplayArena* arena);
};

struct ModifierSequence {
    u32 count;
    SectionModifiers* sections;
};

struct MaterialState {
    u32 mode;
    bool enabled;
    u16 width, height;
};

u32 ModifierBytes(GplSection* section);
void ResetMaterial();
void SetMaterialMode(u32 mode);
void EnableMaterial(bool enabled);
MaterialState* GetMaterial();
void SetMaterialTexture(TextureEntry* entry);

#endif
