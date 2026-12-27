#ifdef AWL_HOST
#include "wlp1/ShopTabs.h"

extern "C" void ShowOverallRegisterTab(ShopMenu* self) {
    self->Find(32)->widget = NULL;
    self->Find(33)->widget = NULL;
    Register::RefreshTab(self, Register::Overall);
}

extern "C" void FormatRegisterSeasonLabels(ShopMenu* self) {
    MenuFormatter formatter;
    TemporaryMenuText format(GetMessageText(gMessageBank, 0x41, 0x2C));
    for (s32 i = 0; i < 4; ++i) {
        formatter.text[0] = GetMessageText(gMessageBank, 0x41, i);
        formatter.Format(self->names[i], format);
    }
}
#else
#include "game/Field.h"
#include "dolphin/types.h"

struct InventorySlot {
    u8 id;
    void* widget;
    u8 actions[0x30];
};

static inline InventorySlot* FindSlot(void* self, u8 id) {
    for (u32 i = 0; i < Field<u32>(self, 0x9BC); i++) {
        InventorySlot* slot = &Field<InventorySlot*>(self, 0x9B8)[i];
        if (slot->id == id) {
            return slot;
        }
    }
    return NULL;
}

extern "C" {
void SelectRegisterButton(void*, s32);
void UpdateRegisterPageArrows(void*);
void BuildRegisterRecords(void*, s32, s32, s32);
void RefreshRegisterPageIcons(void*);
void RefreshRegisterTotals(void*);
void SelectMenuTab(void*, s32);
}

extern "C" void ShowOverallRegisterTab(u8* self) {
    FindSlot(self, 32)->widget = NULL;
    FindSlot(self, 33)->widget = NULL;
    Field<s32>(self, 0x7994) = 2;
    SelectMenuTab(self + 0x7338, Field<s32>(self, 0x7994));
    Field<s32>(self, 0x7990) = 0;
    BuildRegisterRecords(self, Field<s32>(self, 0x79A4), Field<s32>(self, 0x79A8), Field<s32>(self, 0x79AC));
    RefreshRegisterPageIcons(self);
    SelectRegisterButton(self, *Field<u8*>(self, 0x9C0));
    RefreshRegisterTotals(self);
    UpdateRegisterPageArrows(self);
}

struct InventoryFormatter {
    u32* table;
    const u8* strings[8];
    s32 numbers[8];
    u32 values[8];
    u32 flags;
};

struct InventoryText {
    u32* table;
    u32 capacity;
    u8* data;
};

extern "C" {
extern void* gMessageBank;
extern u32 consoleMessageFormatterVtable[];
void* ConstructMessageFormatter(void*);
const u8* GetMessageText(void*, u32, u32);
u32 MeasureFormattedMessageBytes(void*, const u8*);
u8* FormatMessageIntoBuffer(void*, u8*, const u8*);
u8* GetTextBufferData(const InventoryText*);
void ReserveTextBuffer(void*, u32);
void ConstructTemporaryTextBuffer(void*);
void DestroyTemporaryTextBuffer(void*, s16);
void AssignTemporaryTextMessage(InventoryText*, const u8*);
}

static inline void DestroyFormatter(InventoryFormatter* formatter) {
    if (formatter) {
        formatter->table = consoleMessageFormatterVtable;
    }
}

static inline void* GetMessages() {
    return gMessageBank;
}

struct InventoryLabels {
    u8 prefix[0x9C4];
    InventoryText labels[4];
};

extern "C" void FormatRegisterSeasonLabels(InventoryLabels* self) {
    void* messages = GetMessages();
    InventoryFormatter formatter;
    ConstructMessageFormatter(&formatter);
    InventoryText format;
    InventoryText temp;
    ConstructTemporaryTextBuffer(&format);
    ConstructTemporaryTextBuffer(&temp);
    AssignTemporaryTextMessage(&format, GetMessageText(messages, 0x41, 0x2C));
    for (s32 i = 0; i < 4; i++) {
        formatter.strings[0] = GetMessageText(messages, 0x41, i);
        ReserveTextBuffer(&self->labels[i], MeasureFormattedMessageBytes(&formatter, GetTextBufferData(&format)));
        FormatMessageIntoBuffer(&formatter, GetTextBufferData(&self->labels[i]), GetTextBufferData(&format));
    }
    DestroyTemporaryTextBuffer(&temp, -1);
    DestroyTemporaryTextBuffer(&format, -1);
    DestroyFormatter(&formatter);
}
#endif
