#include "game/Virtual.h"

namespace OrderMessages {
struct OrderText {
    OrderText();
    explicit OrderText(const u8* text);
    virtual ~OrderText();
    u8* Data() const;
    void Reserve(u32 size);
    void Assign(const u8* message);
    u32 size;
    u8* data;
};

struct OrderPrompt : VirtualSlots<0, 0x1C> {
    virtual void Display(s32 id, s32 window, bool confirm, u32 style) = 0;
};

struct OrderMessageMenu {
    u8 prefix[0x4C];
    OrderPrompt* prompt;
};

struct OrderMessage {
    s32 id;
    s32 first;
    s32 second;
};

struct OrderAnimalInfo {
    u8 prefix[6];
    u8 bank;
    u32 text;
};

enum AnimalText { Male = 0x28, Female = 0x29 };

struct OrderAnimal {
    s32 type;
    s32 variant;
    s32 field08;
    s32 sex;
};

extern "C" {
extern u8* gSaveGame;
extern void* gDialogTask;
extern void* gMessageBank;
const OrderAnimalInfo* GetAnimalCatalogEntry(s32);
const OrderAnimalInfo* GetOwnedAnimalCatalogEntry(s32);
const OrderAnimalInfo* GetPoultryCatalogEntry(s32);
const u8* GetMessageText(void*, u8, u32);
void SetDialogueString(void*, s32, const u8*);
u8 IsOrderAnimalFemale(s32);
const OrderAnimal* FindCowRecordById(void*, s32);
s32 ResolveSavedNameIndex(s32);
const u8* GetSavedName(void*, s32);
void SetDialogueArgument(void*, s32, s32);
void GetFacilityOrderName(OrderText*, s32);
const OrderAnimal* FindAnimalRecord(void*, s32);
s32 GetLivestockOrderIndex(s32);
s32 GetPoultryOrderIndex(s32);
void SetDialogueNumber(void*, s32, s32);
void FormatSavedOrderSummary(OrderMessageMenu*, OrderText*);

static inline u16 SexLabel(s32 kind) {
    u8 female = IsOrderAnimalFemale(kind);
    u16 sex = Male;
    if (female) {
        sex = Female;
    }
    return sex;
}

void ShowOrderMenuMessage(OrderMessageMenu* self, const OrderMessage* message) {
    OrderText text;
    void* animals = gSaveGame + 0x27E60;
    void* names = gSaveGame + 0x11D00;
    void* dialog = gDialogTask;
    void* messages = gMessageBank;
    if (message->id & 0x20000000) {
        self->prompt->Display(message->id & ~0x20000000, 0, false, 0x70);
        return;
    }
    s32 orderKind;
    s32 animalId;
    s32 secondId;
    s32 selectedId;
    s32 animalIndex;
    switch (message->id) {
    case 11: {
        s32 kind = message->first;
        const OrderAnimalInfo* info = GetAnimalCatalogEntry(kind);
        SetDialogueString(dialog, 0, GetMessageText(messages, info->bank, info->text));
        u16 sex = SexLabel(kind);
        SetDialogueString(dialog, 1, GetMessageText(messages, 0x41, sex));
        self->prompt->Display(message->id, 0, true, 0x70);
        break;
    }
    case 18: {
        s32 first = message->first;
        s32 second = message->second;
        const OrderAnimalInfo* info = GetOwnedAnimalCatalogEntry(FindCowRecordById(animals, first)->type);
        SetDialogueString(dialog, 0, GetSavedName(names, ResolveSavedNameIndex(first)));
        SetDialogueString(dialog, 1, GetMessageText(messages, info->bank, info->text));
        info = GetOwnedAnimalCatalogEntry(FindCowRecordById(animals, second)->type);
        SetDialogueString(dialog, 2, GetSavedName(names, ResolveSavedNameIndex(second)));
        SetDialogueString(dialog, 3, GetMessageText(messages, info->bank, info->text));
        self->prompt->Display(message->id, 0, true, 0x70);
        break;
    }
    case 10:
        SetDialogueString(dialog, 0, GetSavedName(names, ResolveSavedNameIndex(message->first)));
        self->prompt->Display(message->id, 0, true, 0x70);
        break;
    case 13:
        SetDialogueArgument(dialog, 0, message->first);
        self->prompt->Display(message->id, 0, true, 0x70);
        break;
    case 17:
        GetFacilityOrderName(&text, message->first);
        SetDialogueString(dialog, 0, text.Data());
        self->prompt->Display(message->id, 0, true, 0x70);
        break;
    case 15: {
        animalId = message->first;
        const OrderAnimal* animal = FindAnimalRecord(animals, animalId);
        if (animal->type != 29) {
            GetOwnedAnimalCatalogEntry(animal->type);
            GetLivestockOrderIndex(animal->type);
        } else {
            GetPoultryCatalogEntry(animal->variant);
            GetPoultryOrderIndex(animal->variant);
        }
        SetDialogueString(dialog, 0, GetSavedName(names, ResolveSavedNameIndex(animalId)));
        SetDialogueString(dialog, 1, GetMessageText(messages, 0x41, u16(animal->sex == 0 ? Male : Female)));
        self->prompt->Display(message->id, 0, true, 0x70);
        break;
    }
    case 7: {
        orderKind = message->first;
        const OrderAnimalInfo* info = GetAnimalCatalogEntry(orderKind);
        SetDialogueString(dialog, 0, GetMessageText(messages, info->bank, info->text));
        u16 sex = SexLabel(orderKind);
        SetDialogueString(dialog, 1, GetMessageText(messages, 0x41, sex));
        self->prompt->Display(message->id, 0, true, 0x70);
        break;
    }
    case 8:
        SetDialogueString(dialog, 0, GetSavedName(names, ResolveSavedNameIndex(message->first)));
        self->prompt->Display(message->id, 0, true, 0x70);
        break;
    case 9: {
        s32 first = message->first;
        secondId = message->second;
        SetDialogueString(dialog, 0, GetSavedName(names, ResolveSavedNameIndex(first)));
        SetDialogueString(dialog, 1, GetSavedName(names, ResolveSavedNameIndex(secondId)));
        self->prompt->Display(message->id, 0, true, 0x70);
        break;
    }
    case 12:
        SetDialogueArgument(dialog, 0, message->first);
        self->prompt->Display(message->id, 0, true, 0x70);
        break;
    case 16:
        GetFacilityOrderName(&text, message->first);
        SetDialogueString(dialog, 0, text.Data());
        self->prompt->Display(message->id, 0, true, 0x70);
        break;
    case 14: {
        u32 kind = message->first;
        selectedId = kind;
        const OrderAnimal* animal = FindAnimalRecord(animals, selectedId);
        if (animal->type != 29) {
            GetOwnedAnimalCatalogEntry(animal->type);
        } else {
            GetPoultryCatalogEntry(animal->variant);
        }
        SetDialogueString(dialog, 0, GetSavedName(names, ResolveSavedNameIndex(selectedId)));
        u16 sex = SexLabel(kind);
        SetDialogueString(dialog, 1, GetMessageText(messages, 0x41, sex));
        self->prompt->Display(message->id, 0, true, 0x70);
        break;
    }
    case 0x25:
    case 0x26:
    case 0x27:
    case 0x28:
    case 0x29:
    case 0x2A:
    case 0x2B:
    case 0x2C:
    case 0xB2:
    case 0xF4:
    case 0xF6:
        SetDialogueString(dialog, 0, GetSavedName(names, ResolveSavedNameIndex(message->first)));
        self->prompt->Display(message->id, 0, false, 0x70);
        break;
    case 0x32:
    case 0x33:
    case 0x34:
    case 0x35:
    case 0x51:
        SetDialogueArgument(dialog, 0, message->first);
        self->prompt->Display(message->id, 0, false, 0x70);
        break;
    case 0x36:
    case 0x37:
    case 0x38:
    case 0x39:
    case 0x3A:
    case 0x3B:
        SetDialogueArgument(dialog, 0, message->first);
        self->prompt->Display(message->id, 0, false, 0x70);
        break;
    case 0x42:
    case 0x43:
    case 0x44:
        GetFacilityOrderName(&text, message->first);
        SetDialogueString(dialog, 0, text.Data());
        self->prompt->Display(message->id, 0, false, 0x70);
        break;
    case 0x3E:
    case 0x3F:
    case 0x40:
    case 0x41:
    case 0xB4:
    case 0xF8:
        SetDialogueString(dialog, 0, GetSavedName(names, ResolveSavedNameIndex(message->first)));
        self->prompt->Display(message->id, 0, false, 0x70);
        break;
    case 0x24:
    case 0x2D:
    case 0x2E:
    case 0x2F:
    case 0x30:
    case 0x31:
    case 0x3C:
    case 0x3D:
    case 0x45:
    case 0x46:
    case 0x47:
    case 0x48:
    case 0x49:
    case 0x4A:
    case 0x4B:
    case 0x4C:
    case 0x4D:
    case 0x4E:
    case 0x4F:
    case 0x50:
    case 0xB3:
        self->prompt->Display(message->id, 0, false, 0x70);
        break;
    case 0x13:
    case 0x14:
    case 0x15:
    case 0x16:
    case 0x17:
    case 0x18:
        self->prompt->Display(message->id, 1, false, 0x70);
        break;
    case 0x19:
        SetDialogueNumber(dialog, 0, message->first);
        self->prompt->Display(message->id, 1, false, 0x70);
        break;
    case 0x1A:
    case 0x1B:
    case 0x1C:
    case 0x1D:
    case 0x1E:
    case 0x1F:
    case 0x20:
    case 0x21:
    case 0x22:
        self->prompt->Display(message->id, 1, false, 0x70);
        break;
    case 0x23: {
        animalIndex = message->first;
        const OrderAnimalInfo* info = GetOwnedAnimalCatalogEntry(FindCowRecordById(animals, animalIndex)->type);
        SetDialogueString(dialog, 0, GetSavedName(names, ResolveSavedNameIndex(animalIndex)));
        SetDialogueString(dialog, 1, GetMessageText(messages, info->bank, info->text));
        self->prompt->Display(message->id, 1, false, 0x70);
        break;
    }
    case 0xBF:
        FormatSavedOrderSummary(self, &text);
        SetDialogueString(dialog, 0, text.Data());
        self->prompt->Display(0xC6, 0, false, 0x70);
        break;
    }
}
}

} // namespace OrderMessages
