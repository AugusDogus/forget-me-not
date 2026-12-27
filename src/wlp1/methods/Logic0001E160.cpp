#ifdef AWL_HOST
#include "game/Item.h"
#include "game/OrderCatalog.h"
#include "wlp1/OrderPrices.h"

extern "C" {
extern Agc commonIconGraphics;
extern void* gMessageBank;
const u8* GetMessageText(void*, u32, u32);
void ConfigureConsoleItem(ConsoleItem*, Agc*, u16, u16, u8, AgcFrame*);
s32 GetAnimalOrderSalePrice(s32);
s32 GetFacilityPurchasePrice(s32);
const FarmOrders::CatalogEntry* GetAnimalCatalogEntry(s32);
const FarmOrders::CatalogEntry* GetFacilityLabelEntry(s32);
}

namespace OrderChoices {
void ModelPriceSlot::Init(Agc* resource, s32 index) {
    InitIcon(resource, 18 + index);
}

void ProductPriceSlot::Init(Agc* resource, s32) {
    InitIcon(resource, 21);
}

void AlternatePriceSlot::Init(Agc* resource, s32) {
    InitIcon(resource, 22);
}

void ModelPriceSlot::Clear(Agc* resource) {
    InventorySlot::Clear(resource);
    quantity = 0;
}

void ProductPriceSlot::SetItem(s32 facility, Agc* resource) {
    const FarmOrders::CatalogEntry* key = GetFacilityLabelEntry(facility);
    if (!key) return;
    id = facility;
    value = GetFacilityPurchasePrice(id);
    ConfigureConsoleItem(&picture, &commonIconGraphics, key->root, key->group, key->frame, NULL);
    name.SetText(GetMessageText(gMessageBank, key->messageBank, key->messageIndex));
    ShowIcon(resource);
}

void AlternatePriceSlot::SetItem(const OrderList* orders, Agc* resource) {
    const Sale& sale = orders->data.sale;
    if (sale.slot == -1 || sale.kind == OrderList::NoKind) return;
    id = sale.kind;
    value = GetAnimalOrderSalePrice(id);
    const FarmOrders::CatalogEntry* key = GetAnimalCatalogEntry(id);
    ConfigureConsoleItem(&picture, &commonIconGraphics, key->root, key->group, key->frame, NULL);
    SetOrderName(sale.name);
    ShowIcon(resource);
}

void ModelPriceSlot::SetItem(s32 item, s16 count, Agc* resource) {
    if (item == NoItem) return;
    id = item;
    quantity = count;
    // This display treats the signed table field as an unsigned price.
    value = quantity * (static_cast<u16>(itemTable[id].price) * 10);
    SetMenuIconItem(&model, id);
    MenuFormatter formatter;
    TemporaryMenuText format(GetMessageText(gMessageBank, 0x41, 0x33));
    formatter.numbers[0] = quantity;
    formatter.Format(name.text, format);
    ShowIcon(resource);
}
} // namespace OrderChoices
#else
#include "game/Item.h"
#include "game/Field.h"
#include "game/FrameSelection.h"
#include "game/Virtual.h"

struct IconPosition {
    f32 x, y;
};

struct IconSlot : VirtualSlots<0, 0x10> {
    virtual void SetPosition(IconPosition position) = 0;
    virtual void SetDepth(f32 depth) = 0;
};

struct ItemIcon {
    u16 root, group;
    u8 frame;
};

struct NamedItemIcon {
    u16 root, group;
    u8 frame;
    u8 flags;
    u8 messageGroup;
    s32 messageIndex;
};

extern AgcKeys<29> frameKeys_Wlp1_2030;
extern "C" {
extern Agc commonIconGraphics;
void ConfigureConsoleItem(void*, Agc*, u16, u16, u8, void*);
void SetConsoleItemFirstOverlay(void*, s32);
void SetConsoleItemSecondOverlay(void*, s32);
void SetMenuLabelText(void*, const void*);
void* SetMoneyCounterValue(void*, s32);
s32 GetAnimalOrderSalePrice(s32);
s32 GetFacilityPurchasePrice(s32);
const ItemIcon* GetAnimalCatalogEntry(s32);
const NamedItemIcon* GetFacilityLabelEntry(s32);
const u8* GetMessageText(void*, u32, u32);
extern void* gMessageBank;
}

template <int Normal, int Alternate> static inline void SetBackground(u8* self, Agc* resource) {
    s32 root, group;
    u8 frame;
    switch (Field<s32>(self, 0x350)) {
    case 1:
        root = frameKeys_Wlp1_2030.entries[Alternate].root;
        group = frameKeys_Wlp1_2030.entries[Alternate].group;
        frame = frameKeys_Wlp1_2030.entries[Alternate].frame;
        break;
    case 0:
    default:
        root = frameKeys_Wlp1_2030.entries[Normal].root;
        group = frameKeys_Wlp1_2030.entries[Normal].group;
        frame = frameKeys_Wlp1_2030.entries[Normal].frame;
        break;
    }
    ConfigureConsoleItem(self + 4, resource, root, group, frame, 0);
}

static inline void InitIcon(u8* self, Agc* resource, s32 index) {
    const AgcKey& key = frameKeys_Wlp1_2030.entries[index];
    ConfigureConsoleItem(self + 0x158, resource, key.root, key.group, key.frame != 0, 0);
    SetConsoleItemFirstOverlay(self + 0x158, 0);
    SetConsoleItemSecondOverlay(self + 0x158, 1);
    SetBackground<25, 27>(self, resource);
}

static inline void ClearIcon(u8* self, Agc* resource, s32 empty) {
    Field<u8>(self, 0x354) = 0;
    SetBackground<25, 27>(self, resource);
    Field<s32>(self, 0x358) = empty;
    Field<s32>(self, 0x35C) = 0;
}

static inline void ShowIcon(u8* self, Agc* resource) {
    Field<u8>(self, 0x354) = 1;
    SetBackground<26, 28>(self, resource);
    IconSlot* slot = reinterpret_cast<IconSlot*>(self);
    slot->SetPosition(Field<IconPosition>(self, 0x344));
    slot->SetDepth(Field<f32>(self, 0x34C));
}

extern "C" void InitializeModelPriceSlot(u8* self, Agc* resource, s32 index) {
    const AgcKey* table = frameKeys_Wlp1_2030.entries + index;
    u8 root = table[18].root;
    u8 group = table[18].group;
    u8 frame = table[18].frame;
    ConfigureConsoleItem(self + 0x158, resource, root, group, frame != 0, 0);
    SetConsoleItemFirstOverlay(self + 0x158, 0);
    SetConsoleItemSecondOverlay(self + 0x158, 1);
    SetBackground<25, 27>(self, resource);
}

extern "C" void InitializeProductPriceSlot(u8* self, Agc* resource) {
    InitIcon(self, resource, 21);
}

extern "C" void InitializeAlternatePriceSlot(u8* self, Agc* resource) {
    InitIcon(self, resource, 22);
}

extern "C" void ClearModelPriceSlot(u8* self, Agc* resource) {
    ClearIcon(self, resource, 0);
    Field<s32>(self, 0x360) = 0;
}

extern "C" void ClearProductPriceSlot(u8* self, Agc* resource) {
    ClearIcon(self, resource, 5);
}

extern "C" void ClearAlternatePriceSlot(u8* self, Agc* resource) {
    ClearIcon(self, resource, 31);
}

extern "C" void SetProductPriceSlotItem(u8* self, s32 id, Agc* resource) {
    if (id == 5) {
        return;
    }
    Field<s32>(self, 0x358) = id;
    Field<s32>(self, 0x35C) = GetFacilityPurchasePrice(id);
    const NamedItemIcon* key = GetFacilityLabelEntry(id);
    ConfigureConsoleItem(self + 0x360, &commonIconGraphics, key->root, key->group, key->frame, 0);
    SetMenuLabelText(self + 0x4B4, GetMessageText(gMessageBank, key->messageGroup, key->messageIndex));
    SetMoneyCounterValue(self + 0x54C, Field<s32>(self, 0x35C));
    ShowIcon(self, resource);
}

extern "C" void SetAlternatePriceSlotItem(u8* self, u8* item, Agc* resource) {
    if (Field<s8>(item, 0x1B) == -1) {
        return;
    }
    u8* name = item + 8;
    u32 id = Field<u8>(name, 0x12);
    if (id == 31) {
        return;
    }
    Field<s32>(self, 0x358) = id;
    Field<s32>(self, 0x35C) = GetAnimalOrderSalePrice(Field<s32>(self, 0x358));
    const ItemIcon* key = GetAnimalCatalogEntry(Field<s32>(self, 0x358));
    ConfigureConsoleItem(self + 0x360, &commonIconGraphics, key->root, key->group, key->frame, 0);
    SetMenuLabelText(self + 0x4B4, name);
    SetMoneyCounterValue(self + 0x54C, Field<s32>(self, 0x35C));
    ShowIcon(self, resource);
}

struct IconFormatter {
    u32* table;
    const void* strings[8];
    s32 numbers[8];
    u32 arguments[8];
    u32 flags;
};

struct IconText {
    u32* table;
    u32 capacity;
    u8* buffer;
};

extern "C" {
extern u32 consoleMessageFormatterVtable[];
void SetMenuIconItem(void*, s32);
void* ConstructMessageFormatter(void*);
u32 MeasureFormattedMessageBytes(void*, const u8*);
u8* FormatMessageIntoBuffer(void*, u8*, const u8*);
u8* GetTextBufferData(const IconText*);
void ReserveTextBuffer(void*, u32);
void ConstructTemporaryTextBuffer(void*);
void DestroyTemporaryTextBuffer(void*, s16);
}

static inline void DestroyFormatter(IconFormatter* formatter) {
    if (formatter) {
        formatter->table = consoleMessageFormatterVtable;
    }
}

extern "C" void SetModelPriceSlotItem(u8* self, s32 id, s16 quantity, Agc* resource) {
    void* messages;
    if (!id) {
        return;
    }
    const ItemInfo* item = &itemTable[id];
    s32 count = quantity;
    Field<s32>(self, 0x358) = id;
    // This display treats the signed table field as an unsigned price.
    u16 price = reinterpret_cast<const u16&>(item->price);
    Field<s32>(self, 0x35C) = count;
    Field<s32>(self, 0x360) = count * (price * 10);
    SetMenuIconItem(self + 0x364, id);
    messages = gMessageBank;
    IconFormatter formatter;
    ConstructMessageFormatter(&formatter);
    IconText name;
    ConstructTemporaryTextBuffer(&name);
    const u8* format = GetMessageText(messages, 0x41, 0x33);
    formatter.numbers[0] = count;
    ReserveTextBuffer(&name, MeasureFormattedMessageBytes(&formatter, format));
    SetMenuLabelText(self + 0x5B4, FormatMessageIntoBuffer(&formatter, GetTextBufferData(&name), format));
    SetMoneyCounterValue(self + 0x64C, Field<s32>(self, 0x360));
    ShowIcon(self, resource);
    DestroyTemporaryTextBuffer(&name, -1);
    DestroyFormatter(&formatter);
}

struct IconWidget : VirtualSlots<4, 8> {
    virtual void SetPosition(const IconPosition& position) = 0;
};

extern "C" IconPosition orderIconPositions[5];

static inline void PositionBackground(u8* self, IconPosition& origin) {
    IconPosition pos;
    origin.x = 0.0f;
    Field<IconPosition>(self, 0x344).x = origin.x + orderIconPositions[0].x;
    Field<IconPosition>(self, 0x344).y = origin.y;
    pos.x = origin.x + orderIconPositions[0].x;
    pos.y = origin.y + orderIconPositions[0].y;
    Field<IconWidget>(self, 4).SetPosition(pos);
    pos.x = origin.x + orderIconPositions[1].x;
    pos.y = origin.y + orderIconPositions[1].y;
    Field<IconWidget>(self, 0x158).SetPosition(pos);
    pos.x = 80.0f + (origin.x + orderIconPositions[4].x);
    pos.y = -4.0f + (origin.y + orderIconPositions[4].y);
    Field<IconWidget>(self, 0x2AC).SetPosition(pos);
}

template <int Icon, int Label, int Counter>
static inline void PositionContent(u8* self, IconPosition& origin) {
    IconPosition pos;
    origin.x = 0.0f;
    pos.x = origin.x + orderIconPositions[2].x;
    pos.y = origin.y + orderIconPositions[2].y;
    Field<IconWidget>(self, Icon).SetPosition(pos);
    pos.x = origin.x + orderIconPositions[3].x;
    pos.y = -8.0f + (origin.y + orderIconPositions[3].y);
    Field<IconWidget>(self, Label).SetPosition(pos);
    pos.x = origin.x + orderIconPositions[4].x;
    pos.y = -16.0f + (origin.y + orderIconPositions[4].y);
    Field<IconWidget>(self, Counter).SetPosition(pos);
    PositionBackground(self, origin);
}

extern "C" void SetModelPriceSlotPosition(u8* self, IconPosition& origin) {
    PositionContent<0x364, 0x5B4, 0x64C>(self, origin);
}

extern "C" void SetProductPriceSlotPosition(u8* self, IconPosition& origin) {
    PositionContent<0x360, 0x4B4, 0x54C>(self, origin);
}

extern "C" void SetAlternatePriceSlotPosition(u8* self, IconPosition& origin) {
    PositionContent<0x360, 0x4B4, 0x54C>(self, origin);
}
#endif
