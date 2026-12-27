#include "game/OrderSlots.h"
#include "game/Field.h"
#include "game/FrameSelection.h"

struct ItemIcon {
    u16 root, group;
    u8 frame;
};

extern AgcKeys<29> frameKeys_Wlp1_2030;
extern "C" {
extern Agc commonIconGraphics;
void ConfigureConsoleItem(void*, Agc*, u16, u16, u8, void*);
void SetConsoleItemFirstOverlay(void*, s32);
void SetConsoleItemSecondOverlay(void*, s32);
void* SetMoneyCounterValue(void*, s32);
s32 GetAnimalPurchasePrice(s32);
s32 GetBreedingOrderPrice(s32);
const ItemIcon* GetAnimalCatalogEntry(s32);
const ItemIcon* GetBreedingCatalogEntry();
u8 IsOrderAnimalFemale(s32);
}

template <int Normal, int Alternate>
static inline void SetBackground(InventorySlot* self, Agc* resource) {
    s32 root, group;
    u8 frame;
    switch (self->style) {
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
    ConfigureConsoleItem(&self->background, resource, root, group, frame, 0);
}

inline void InventorySlot::InitIcon(Agc* resource) {
    const AgcKey& key = frameKeys_Wlp1_2030.entries[17];
    ConfigureConsoleItem(&overlay, resource, key.root, key.group, key.frame != 0, 0);
    SetConsoleItemFirstOverlay(&overlay, 0);
    SetConsoleItemSecondOverlay(&overlay, 1);
    SetBackground<25, 27>(this, resource);
}

template <class Slot> static inline void ClearIcon(Slot* self, Agc* resource) {
    self->occupied = 0;
    SetBackground<25, 27>(self, resource);
    self->id = 31;
    self->value = 0;
}

static inline void ShowIcon(InventorySlot* self, Agc* resource) {
    self->occupied = 1;
    SetBackground<26, 28>(self, resource);
    IconOrigin position = self->origin;
    self->SetPosition(position);
    self->SetDepth(self->depth);
}

void ItemPriceSlot::Init(Agc* resource, s32) {
    InitIcon(resource);
}

void NamedPriceSlot::Init(Agc* resource, s32) {
    InitIcon(resource);
}

void ItemPriceSlot::Clear(Agc* resource) {
    ClearIcon(this, resource);
}

void NamedPriceSlot::Clear(Agc* resource) {
    ClearIcon(this, resource);
}

static inline void SetItemIcon(ItemPriceSlot* self, u32 id, Agc* resource) {
    if (id != 31) {
        self->id = id;
        self->value = GetAnimalPurchasePrice(self->id);
        const ItemIcon* key = GetAnimalCatalogEntry(self->id);
        ConfigureConsoleItem(&self->picture, &commonIconGraphics, key->root, key->group, key->frame, 0);
        ConfigureConsoleItem(&self->badge, &commonIconGraphics, 0, IsOrderAnimalFemale(self->id) ? 24 : 23, 0, 0);
        SetMoneyCounterValue(&self->price, self->value);
        ShowIcon(self, resource);
    }
}

void ItemPriceSlot::SetItem(const void* item, Agc* resource) {
    u32 id = Field<u8>(item, 0x2E);
    if (id != 31) {
        SetItemIcon(this, id, resource);
    }
}

void NamedPriceSlot::SetItem(const void* item, Agc* resource) {
    if (Field<s8>(item, 0x2C) == -1) {
        return;
    }
    const u8* label = static_cast<const u8*>(item) + 0x1C;
    if (Field<u8>(label, 0xF) == 31) {
        return;
    }
    if (Field<s8>(label, 0x11) != -1) {
        hasName = 1;
    } else {
        hasName = 0;
    }
    id = Field<u8>(label, 0xF);
    if (hasName) {
        value = 0;
    } else {
        value = GetBreedingOrderPrice(id);
    }
    const ItemIcon* key = GetBreedingCatalogEntry();
    ConfigureConsoleItem(&picture, &commonIconGraphics, key->root, key->group, key->frame, 0);
    SetMenuLabelText(&name, label);
    SetMoneyCounterValue(&price, value);
    ShowIcon(this, resource);
}

ModelPriceSlot::~ModelPriceSlot() {}

ProductPriceSlot::~ProductPriceSlot() {}

AlternatePriceSlot::~AlternatePriceSlot() {}
