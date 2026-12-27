#include "game/CropItem.h"
#include "game/Field.h"
#ifdef AWL_HOST
#include "game/SaveGame.h"
#endif

struct MenuFormatter {
    MenuFormatter();

    virtual ~MenuFormatter() {}

    const u8* text[8];
    u32 numbers[8];
    u8 fields44[0x24];
};

struct MenuText {
    explicit MenuText(u32);
    virtual ~MenuText();
    u32 capacity;
    u8* data;
};

extern "C" {
CropItemShort GetCropSpecies(const CropItem*);
extern void* gMessageBank;
#ifndef AWL_HOST
extern u8* gSaveGame;
#endif
const u8* GetMessageText(void*, u32, u32);
u32 MeasureFormattedMessageBytes(MenuFormatter*, const u8*);
u8* FormatMessageIntoBuffer(MenuFormatter*, u8*, const u8*);
u8* GetTextBufferData(const MenuText*);
MenuText* AssignTextBufferMessage(MenuText*, const u8*);
const u8* GetItemName(u32);
bool IsMilkItem(s32, bool);
s32 GetMilkQualityIndex(s32);
#ifndef AWL_HOST
const u8* GetSavedName(void*, s32);
#endif
s32 ResolveSavedNameIndex(s32);

static inline void SetFormatted(MenuText* self, MenuFormatter& formatter, const u8* format) {
    MenuText text(MeasureFormattedMessageBytes(&formatter, format));
    AssignTextBufferMessage(self, FormatMessageIntoBuffer(&formatter, GetTextBufferData(&text), format));
}

MenuText* FormatMenuItemName(MenuText* self, s32 item) {
    void* messages = gMessageBank;
    const u8* format;
    MenuFormatter formatter;
    const u8* name = GetItemName(item);
    CropItem crop(item);
    if (GetCropSpecies(&crop)) {
        const u8* quality = GetMessageText(messages, 0x41, crop.Quality() + 0x38);
        format = GetMessageText(messages, 0x41, 0x3d);
        formatter.text[0] = name;
        formatter.text[1] = quality;
        if (crop.AllSeasons()) {
            formatter.text[2] = GetMessageText(messages, 0x41, 0x3b);
        }
        if (crop.AllSoils()) {
            formatter.text[3] = GetMessageText(messages, 0x41, 0x3c);
        }
        SetFormatted(self, formatter, format);
    } else if (IsMilkItem(item, false)) {
        const u8* quality = GetMessageText(messages, 0x41, GetMilkQualityIndex(item) + 0x37);
        format = GetMessageText(messages, 0x41, 0x3e);
        formatter.text[0] = name;
        formatter.text[1] = quality;
        SetFormatted(self, formatter, format);
    } else {
        SetFormatted(self, formatter, name);
    }
    return self;
}

MenuText* GetMenuSlotName(MenuText* self, s32 id) {
#ifdef AWL_HOST
    SavedNames* names = &gSaveGame->names;
#else
    u8* names = gSaveGame + 0x11d00;
#endif
    void* messages = gMessageBank;
    if (id == 1 || (id >= 49 && id <= 64)) {
        AssignTextBufferMessage(self, GetSavedName(names, ResolveSavedNameIndex(id)));
    } else {
        switch (id) {
        case 41:
            AssignTextBufferMessage(self, GetMessageText(messages, 0x41, 0xaa));
            break;
        case 42:
            AssignTextBufferMessage(self, GetMessageText(messages, 0x41, 0xab));
            break;
        case 43: {
#ifdef AWL_HOST
            s32 resident = gSaveGame->catId;
#else
            s32 resident = Field<s32>(gSaveGame, 0x29a64);
#endif
            if (resident != -1) {
                AssignTextBufferMessage(self, GetSavedName(names, ResolveSavedNameIndex(resident)));
            }
            break;
        }
        case 39:
        case 40: {
#ifdef AWL_HOST
            s32 resident = gSaveGame->dogId;
#else
            s32 resident = Field<s32>(gSaveGame, 0x29a60);
#endif
            if (resident != -1) {
                AssignTextBufferMessage(self, GetSavedName(names, ResolveSavedNameIndex(resident)));
            }
            break;
        }
        }
    }
    return self;
}
}
