#include "game/DisplayListBuilder.h"

static char modifierName[] = "CreateModifierSequence";

static inline u32 AlignedSize(u32 bytes) {
    return (bytes + 31) & ~31;
}

void CreateModifierSequence(ModifierSequence** out, GeoPalette* palette) {
    u32 tables = sizeof(ModifierSequence) + palette->count * sizeof(SectionModifiers);
    u32 lists = 0;
    for (u32 i = 0; i < palette->count; ++i) {
        GplSection* section = palette->entries[i].section;
        if (section->display) {
            tables += section->display->count * sizeof(GplModifier);
            lists += ModifierBytes(section);
        }
    }

    DisplayArena arena;
    tables = AlignedSize(tables);
    u32 total = tables;
    total += lists;
    arena.Init(DisplayAlloc(total, modifierName));
    *out = static_cast<ModifierSequence*>(arena.Allocate(sizeof(ModifierSequence)));
    (*out)->count = palette->count;
    (*out)->sections = static_cast<SectionModifiers*>(arena.Allocate((*out)->count * sizeof(SectionModifiers)));

    for (u32 i = 0; i < (*out)->count; ++i) {
        GplSection* section = palette->entries[i].section;
        SectionModifiers* mods = &(*out)->sections[i];
        mods->count = section->display->count;
        mods->items = static_cast<GplModifier*>(arena.Allocate(mods->count * sizeof(GplModifier)));
        if (section->display) {
            for (u32 j = 0; j < section->display->count; ++j) {
                GplModifier* modifier = &mods->items[j];
                modifier->command = &section->display->commands[j];
                modifier->texture = 0;
                modifier->list.words = 0;
                modifier->list.length = 0;
                modifier->hook = 0;
            }
        }
    }

    // GPU command lists start on cache line boundaries after the CPU tables.
    arena.cursor = reinterpret_cast<u8*>((reinterpret_cast<unsigned long>(arena.cursor) + 31) & ~31UL);
    for (u32 i = 0; i < (*out)->count; ++i) {
        GplSection* section = palette->entries[i].section;
        SectionModifiers* mods = &(*out)->sections[i];
        if (section->display) {
            mods->Build(section, &arena);
        }
    }
}

u32 ModifierBytes(GplSection* section) {
    GplDisplay* display = section->display;
    u32 i = 0;
#ifdef AWL_HOST
    u32 result = HostSetupBytes;
#else
    u32 result = 96;
#endif
    for (; i < display->count; ++i) {
        u8 type = display->commands[i].type;
        u32 bytes;
        switch (type) {
        case 1:
#ifdef AWL_HOST
            bytes = HostTextureBytes;
#else
            bytes = 45;
#endif
            break;
        case 2:
            bytes = 21;
            break;
        case 3:
        case 0x80: {
            u32 count = type == 0x80 ? 2 : 1;
            bytes = count * 10;
            bytes += ((count + 1) >> 1) * 5;
            bytes += 46;
            break;
        }
        case 4:
            bytes = 0;
            break;
        default:
            bytes = 0;
            break;
        }
        result += AlignedSize(bytes);
    }
    return result;
}

#ifdef AWL_HOST
u32 gDisplayListBuffer[HostSetupBytes / sizeof(u32)];
#else
u32 gDisplayListBuffer[64];
#endif
GDLObj gDisplayListObject;

void SectionModifiers::Build(GplSection* section, DisplayArena* arena) {
    ResetMaterial();
    BeginList();
    SetupGplArrays(section);
    EndList(&setup, arena);
    for (u32 i = 0; i < count; ++i) {
        GplModifier* item = &items[i];
        item->list.Build(item->command, arena);
    }
}

void DisplayList::Build(GplCommand* command, DisplayArena* arena) {
    BeginList();
    switch (command->type) {
    case 1:
        // Texture commands are generated later, when a palette is bound.
#ifdef AWL_HOST
        words = static_cast<u32*>(arena->Allocate(HostTextureBytes));
#else
        words = static_cast<u32*>(arena->Allocate(64));
#endif
        return;
    case 2:
        SetGplDescriptor(command->value);
        break;
    case 3:
        SetMaterialMode(command->value);
        SetupGplTev(GetMaterial());
        break;
    case 4:
        break;
    case 0x80:
        EnableMaterial(command->slot != 0);
        SetupGplTev(GetMaterial());
        break;
    }
    EndList(this, arena);
}
