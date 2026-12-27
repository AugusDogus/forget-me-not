#ifdef AWL_HOST
#include "game/SaveGame.h"
#else
#include "game/Field.h"
#include "game/ObjectBoxStorage.h"
#include "game/Storage.h"
#include "game/Rucksack.h"
#endif
#include "wlp1/OrderScreen.h"

#ifdef AWL_HOST
typedef MenuFormatter OrderFormatter;
#else
struct OrderFormatter {
    OrderFormatter();

    virtual ~OrderFormatter() {}

    const u8* text[8];
    s32 numbers[8];
    u32 arguments[8];
    u32 flags;
};
#endif

namespace OrderChoices {
enum { OrderMessageBank = 0x41, PriceFormatMessage = 0x1D };

extern "C" {
const u8* GetItemName(s32);
void ResetMessageFormat(OrderFormatter*);
#ifdef AWL_HOST
u8 IsFacilityOwnedOrUnderConstruction(s32);
MenuTextBuffer* GetFacilityOrderName(MenuTextBuffer*, s32);
#else
u32 MeasureFormattedMessageBytes(OrderFormatter*, const u8*);
u8* FormatMessageIntoBuffer(OrderFormatter*, u8*, const u8*);
u8* GetTextBufferData(const OrderText*);
void AssignTextBufferMessage(OrderText*, const u8*);
void ReserveTextBuffer(OrderText*, u32);
bool IsFacilityOwnedOrUnderConstruction(s32);
u32 GetPackedArrayValue(void*, s32);
void GetFacilityOrderName(OrderText*, s32);
void SetNumberPickerRange(OrderQuantity*, s32, s32, s32);
#endif
s32 GetFacilityPurchasePrice(s32);
}

static inline void Format(OrderFormatter* formatter, OrderText* text, const u8* source) {
    ReserveTextBuffer(text, MeasureFormattedMessageBytes(formatter, source));
    FormatMessageIntoBuffer(formatter, GetTextBufferData(text), source);
}

extern "C" void ShowSheepPurchaseOption(OrderMenu* self, OrderStep* page) {
    void* messages = gMessageBank;
    OrderFormatter formatter;
    page->count = 1;
    GetOrderAnimalDisplayName(&self->labels[0], 24);
    const u8* price = GetMessageText(messages, OrderMessageBank, PriceFormatMessage);
    formatter.numbers[0] = GetAnimalPurchasePrice(24);
    Format(&formatter, &self->prices[0], price);
    self->ShowList(page->count, self->prices);
    self->choices.showMarker = true;
    self->page = orderPages[page->kind];
}

extern "C" void ShowChickenPurchaseOptions(OrderMenu* self, OrderStep* page) {
    void* messages = gMessageBank;
    OrderFormatter formatter;
    page->count = 2;
    GetOrderAnimalDisplayName(&self->labels[0], 25);
    GetOrderAnimalDisplayName(&self->labels[1], 26);
    const u8* price = GetMessageText(messages, OrderMessageBank, PriceFormatMessage);
    formatter.numbers[0] = GetAnimalPurchasePrice(25);
    Format(&formatter, &self->prices[0], price);
    formatter.numbers[0] = GetAnimalPurchasePrice(26);
    Format(&formatter, &self->prices[1], price);
    self->ShowList(page->count, self->prices);
    self->choices.showMarker = true;
    self->page = orderPages[page->kind];
}

extern "C" void ShowBreedingMethodChoices(OrderMenu* self, OrderStep* page) {
    void* messages = gMessageBank;
    page->count = 2;
    AssignTextBufferMessage(&self->labels[0], GetMessageText(messages, OrderMessageBank, 0x48));
    AssignTextBufferMessage(&self->labels[1], GetMessageText(messages, OrderMessageBank, 0x49));
    self->ShowList(page->count, NULL);
    self->choices.showMarker = true;
    self->page = orderPages[page->kind];
}

extern "C" void ShowOrderItemCategories(OrderMenu* self, OrderStep* page) {
    void* messages = gMessageBank;
    page->count = 2;
    AssignTextBufferMessage(&self->labels[0], GetMessageText(messages, OrderMessageBank, 0x46));
    AssignTextBufferMessage(&self->labels[1], GetMessageText(messages, OrderMessageBank, 0x47));
    self->ShowList(page->count, NULL);
    self->choices.showMarker = true;
    self->page = orderPages[page->kind];
}

static inline void* Messages() {
    return gMessageBank;
}

struct OrderProduct {
    const ItemInfo* info;

    explicit OrderProduct(s32 item) : info(&itemTable[item]) {}
#ifdef AWL_HOST
    u32 UnitPrice() const { return static_cast<u16>(info->price) * 10; }
#else
    u32 UnitPrice() const { return reinterpret_cast<const u16&>(info->price) * 10; }
#endif
};

extern "C" void ShowFarmToolOrderList(OrderMenu* self, OrderStep* page) {
    void* messages = Messages();
    OrderFormatter formatter;
    s32 count = 0;
    for (s32 i = 0; i < 8; ++i) {
        s32 item = FarmToolId(i);
        if (!HasTool(item)) {
            const u8* name = GetItemName(item);
            Format(&formatter, &self->labels[count], name);
            name = GetMessageText(messages, OrderMessageBank, PriceFormatMessage);
            formatter.numbers[0] = OrderProduct(item).UnitPrice();
            Format(&formatter, &self->prices[count], name);
            ResetMessageFormat(&formatter);
            self->tools[count++] = i;
        }
    }
    page->count = count;
    self->ShowList(count, self->prices);
    self->choices.showMarker = true;
    self->page = orderPages[page->kind];
}

extern "C" void ShowAnimalSupplyOrderList(OrderMenu* self, OrderStep* page) {
    void* messages = gMessageBank;
    OrderFormatter formatter;
    page->count = 3;
    for (s32 i = 0; i < page->count; ++i) {
        s32 item = AnimalSupplyId(i);
        const u8* name = GetItemName(item);
        Format(&formatter, &self->labels[i], name);
        name = GetMessageText(messages, OrderMessageBank, PriceFormatMessage);
        formatter.numbers[0] = OrderProduct(item).UnitPrice();
        Format(&formatter, &self->prices[i], name);
        ResetMessageFormat(&formatter);
    }
    self->ShowList(page->count, self->prices);
    self->choices.showMarker = true;
    self->page = orderPages[page->kind];
}

extern "C" void ShowFacilityOrderList(OrderMenu* self, OrderStep* page) {
    s32 i, count;
    const u8* price = GetMessageText(gMessageBank, OrderMessageBank, PriceFormatMessage);
    count = 0;
    for (i = 0; i < 4; ++i) {
#ifdef AWL_HOST
        if (!IsFacilityOwnedOrUnderConstruction(i) && (i != 3 || gSaveGame->eventFlags.completed.Test(0x131))) {
#else
        if (!IsFacilityOwnedOrUnderConstruction(i) && (i != 3 || GetPackedArrayValue(gSaveGame + 0x120A4, 0x131))) {
#endif
            OrderFormatter formatter;
            GetFacilityOrderName(&self->labels[count], i);
            formatter.numbers[0] = GetFacilityPurchasePrice(i);
            Format(&formatter, &self->prices[count], price);
            self->tools[count++] = i;
        }
    }
    page->count = count;
    self->ShowList(count, self->prices);
    self->choices.showMarker = true;
    self->page = orderPages[page->kind];
}

struct OrderMessages {
    void* table;

    OrderMessages() : table(Messages()) {}
    const u8* PriceFormat() const { return GetMessageText(table, OrderMessageBank, PriceFormatMessage); }
};

extern "C" void FormatSupplyOrderQuote(OrderMenu* self) {
    OrderMessages messages;
    s32 item = self->CurrentItem();
    const u8* text;
    OrderFormatter formatter;
    s32 count = 1;
    text = GetItemName(item);
    Format(&formatter, &self->labels[0], text);
    text = messages.PriceFormat();
    OrderProduct product(item);
    if (self->quantity.enabled == 1) {
        count = GetNumberPickerValue(&self->quantity);
    }
    formatter.numbers[0] = count * product.UnitPrice();
    Format(&formatter, &self->prices[0], text);
    ResetMessageFormat(&formatter);
}

static inline u32 OrderLimit(const OrderMenu* self) {
#ifdef AWL_HOST
    const ItemBox* inventory = &gSaveGame->shelf;
#else
    const ObjectBoxStorage* inventory = &Field<ObjectBoxStorage>(gSaveGame, 0x14D0);
#endif
    s32 item = self->CurrentItem();
    u32 room = inventory->Limit();
    room -= inventory->Quantity(item);
    const u32 unitPrice = OrderProduct(item).UnitPrice();
#ifdef AWL_HOST
    const u32 affordable = self->balance.amount.value / unitPrice;
    return room < affordable ? room : affordable;
#else
    return room < self->balance.current / unitPrice ? room : self->balance.current / unitPrice;
#endif
}

extern "C" void OpenSupplyOrderQuantityPicker(OrderMenu* self, OrderStep* page) {
    u32 limit = OrderLimit(self);
#ifdef AWL_HOST
    self->quantity.SetRange(limit, 1, self->amount);
#else
    SetNumberPickerRange(&self->quantity, limit, 1, self->amount);
#endif
    self->quantity.enabled = 1;
    FormatSupplyOrderQuote(self);
    page->count = 1;
    self->ShowList(page->count, self->prices);
    self->choices.showMarker = false;
    self->page = orderPages[page->kind];
}

#ifdef AWL_HOST
typedef SavedNames SaleNames;
extern "C" {
u32 CountLivestockByKind(AnimalData*, s32);
u32 CountBirdsBySpecies(AnimalData*, s32);
AnimalRecord* GetCowRecordByIndex(AnimalData*, u32);
AnimalRecord* GetSheepOrGoatRecordByIndex(AnimalData*, s32, u32);
AnimalRecord* GetBirdRecordByIndex(AnimalData*, s32, u32);
s32 GetBreedingFeeQuote(u32);
u8 IsOrderAnimalFemale(s32);
#else
struct AnimalData;
struct AnimalNames;
typedef void SaleNames;

extern "C" {
s32 CountLivestockByKind(void*, s32);
s32 CountBirdsBySpecies(void*, s32);
OrderAnimal* GetCowRecordByIndex(void*, s32);
OrderAnimal* GetSheepOrGoatRecordByIndex(void*, s32, s32);
OrderAnimal* GetBirdRecordByIndex(void*, s32, u32);
s32 GetBreedingFeeQuote(s32);
bool IsOrderAnimalFemale(s32);
#endif
s32 GetLivestockSaleQuote(s32);
s32 GetPoultrySaleQuote(s32);
}

static inline SaleNames* GetNames() {
#ifdef AWL_HOST
    return &gSaveGame->names;
#else
    return gSaveGame + 0x11D00;
#endif
}

extern "C" void ShowBreedingAnimalList(OrderMenu* self, OrderStep* page, bool female, bool showKind) {
    s32 i;
    s32 count;
    s32 kinds[8];
#ifdef AWL_HOST
    AnimalData* records = &gSaveGame->animals;
#else
    AnimalData* records = &Field<AnimalData>(gSaveGame, 0x27E60);
#endif
    count = 0;
    s32 total = CountLivestockByKind(records, 1);
    for (i = 0; i < total; ++i) {
        OrderAnimal* animal = GetCowRecordByIndex(records, i);
        if (animal) {
            kinds[count] = animal->kind;
            if (female == IsOrderAnimalFemale(kinds[count]) && animal->id != -1) {
                page->options[count++] = animal->id;
            }
        }
    }
    page->count = count;
    if (page->count != 0) {
#ifdef AWL_HOST
        SavedNames* names = GetNames();
#else
        AnimalNames* names = &Field<AnimalNames>(gSaveGame, 0x11D00);
#endif
        void* messages = Messages();
        if (!showKind) {
            for (i = 0; i < page->count; ++i) {
                OrderFormatter formatter;
                AssignTextBufferMessage(&self->labels[i], GetSavedName(names, ResolveSavedNameIndex(page->options[i])));
                const u8* price = GetMessageText(messages, OrderMessageBank, PriceFormatMessage);
                formatter.numbers[0] = GetBreedingFeeQuote(kinds[i]);
                Format(&formatter, &self->prices[i], price);
            }
            self->ShowList(page->count, self->prices);
        } else {
            for (i = 0; i < page->count; ++i) {
                OrderFormatter formatter;
                OrderText type;
                const u8* text = GetMessageText(messages, OrderMessageBank, 0x1E);
                GetOrderAnimalDisplayName(&type, kinds[i]);
                formatter.text[0] = GetSavedName(names, ResolveSavedNameIndex(page->options[i]));
                formatter.text[1] = GetTextBufferData(&type);
                Format(&formatter, &self->labels[i], text);
            }
            self->ShowList(page->count, NULL);
        }
    }
    self->choices.showMarker = true;
    self->page = orderPages[page->kind];
}

extern "C" void ShowAnimalSaleCategories(OrderMenu* self, OrderStep* page) {
#ifdef AWL_HOST
    AnimalData* records = &gSaveGame->animals;
#else
    AnimalData* records = &Field<AnimalData>(gSaveGame, 0x27E60);
#endif
    void* messages = gMessageBank;
    s32 count = 0;
    self->page = orderPages[page->kind];
    s32 total = CountLivestockByKind(records, 1);
    for (s32 i = 0; i < total; ++i) {
        if (GetCowRecordByIndex(records, i)) {
            AssignTextBufferMessage(&self->labels[count], GetMessageText(messages, OrderMessageBank, 0x41));
            self->page.next[count++] = CattleSale;
            break;
        }
    }
    total = CountBirdsBySpecies(records, 0);
    for (s32 i = 0; i < total; ++i) {
        if (GetBirdRecordByIndex(records, 0, i)) {
            AssignTextBufferMessage(&self->labels[count], GetMessageText(messages, OrderMessageBank, 0x42));
            self->page.next[count++] = ChickenSale;
            break;
        }
    }
    total = CountLivestockByKind(records, 24);
    for (s32 i = 0; i < total; ++i) {
        if (GetSheepOrGoatRecordByIndex(records, 24, i)) {
            AssignTextBufferMessage(&self->labels[count], GetMessageText(messages, OrderMessageBank, 0x43));
            self->page.next[count++] = SheepSale;
            break;
        }
    }
    total = CountBirdsBySpecies(records, 3);
    for (s32 i = 0; i < total; ++i) {
        if (GetBirdRecordByIndex(records, 3, i)) {
            AssignTextBufferMessage(&self->labels[count], GetMessageText(messages, OrderMessageBank, 0x44));
            self->page.next[count++] = DuckSale;
            break;
        }
    }
    page->count = count;
    self->ShowList(page->count, NULL);
    self->choices.showMarker = true;
}

extern "C" void ShowCattleSaleList(OrderMenu* self, OrderStep* page) {
    s32 i, count;
#ifdef AWL_HOST
    AnimalData* records = &gSaveGame->animals;
#else
    void* records = gSaveGame + 0x27E60;
#endif
    s32 kinds[8];
    count = 0;
    s32 total = CountLivestockByKind(records, 1);
    for (i = 0; i < total; ++i) {
        OrderAnimal* animal = GetCowRecordByIndex(records, i);
        if (animal) {
            kinds[count] = animal->kind;
            s32 id = animal->id;
            if (id != -1) {
                page->options[count++] = id;
            }
        }
    }
    page->count = count;
    if (page->count != 0) {
        SaleNames* names = GetNames();
        const u8* price = GetMessageText(Messages(), OrderMessageBank, PriceFormatMessage);
        for (i = 0; i < page->count; ++i) {
            OrderFormatter formatter;
            AssignTextBufferMessage(&self->labels[i], GetSavedName(names, ResolveSavedNameIndex(page->options[i])));
            formatter.numbers[0] = GetLivestockSaleQuote(kinds[i]);
            Format(&formatter, &self->prices[i], price);
        }
        self->ShowList(page->count, self->prices);
    }
    self->page = orderPages[page->kind];
}

extern "C" void ShowSheepSaleList(OrderMenu* self, OrderStep* page) {
    s32 i, count;
#ifdef AWL_HOST
    AnimalData* records = &gSaveGame->animals;
#else
    void* records = gSaveGame + 0x27E60;
#endif
    s32 kinds[8];
    count = 0;
    s32 total = CountLivestockByKind(records, 24);
    for (i = 0; i < total; ++i) {
        OrderAnimal* animal = GetSheepOrGoatRecordByIndex(records, 24, i);
        if (animal) {
            kinds[count] = animal->kind;
            s32 id = animal->id;
            if (id != -1) {
                page->options[count++] = id;
            }
        }
    }
    page->count = count;
    if (page->count != 0) {
        SaleNames* names = GetNames();
        const u8* price = GetMessageText(Messages(), OrderMessageBank, PriceFormatMessage);
        for (i = 0; i < page->count; ++i) {
            OrderFormatter formatter;
            AssignTextBufferMessage(&self->labels[i], GetSavedName(names, ResolveSavedNameIndex(page->options[i])));
            formatter.numbers[0] = GetLivestockSaleQuote(kinds[i]);
            Format(&formatter, &self->prices[i], price);
        }
        self->ShowList(page->count, self->prices);
    }
    self->choices.showMarker = true;
    self->page = orderPages[page->kind];
}

extern "C" void ShowPoultrySaleList(OrderMenu* self, OrderStep* page, s32 kind) {
    s32 i, count;
#ifdef AWL_HOST
    AnimalData* records = &gSaveGame->animals;
#else
    void* records = gSaveGame + 0x27E60;
#endif
    s32 types[3];
    s32 kinds[8];
    switch (kind) {
    case 3:
    case 4:
        types[0] = 3;
        types[1] = 4;
        break;
    case 0:
    case 1:
    case 2:
    default:
        types[0] = 0;
        types[1] = 1;
        types[2] = 2;
        break;
    }
    count = 0;
    // Only the first type in the selected group appears on this page.
    for (s32 j = 0; j < 1; ++j) {
        u32 total = CountBirdsBySpecies(records, types[j]);
        for (i = 0; i < total; ++i) {
            OrderAnimal* animal = GetBirdRecordByIndex(records, types[j], i);
            if (animal) {
                s32 id = animal->id;
                if (id != -1) {
                    kinds[count] = animal->variant;
                    page->options[count++] = id;
                }
            }
        }
    }
    page->count = count;
    if (page->count != 0) {
        SaleNames* names = GetNames();
        const u8* price = GetMessageText(Messages(), OrderMessageBank, PriceFormatMessage);
        for (i = 0; i < page->count; ++i) {
            OrderFormatter formatter;
            AssignTextBufferMessage(&self->labels[i], GetSavedName(names, ResolveSavedNameIndex(page->options[i])));
            formatter.numbers[0] = GetPoultrySaleQuote(kinds[i]);
            Format(&formatter, &self->prices[i], price);
        }
        self->ShowList(page->count, self->prices);
    }
    self->choices.showMarker = true;
    self->page = orderPages[page->kind];
}
} // namespace OrderChoices
