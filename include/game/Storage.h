#ifndef GAME_STORAGE_H
#define GAME_STORAGE_H

#include "game/PackedArray.h"

struct Quantity : PackedValue {
    Quantity(const PackedValue& entry) : PackedValue(entry) {}
    virtual ~Quantity() {}
    operator s16() const { return value; }
    void operator=(s16 amount) { value = amount; }
};

struct Quantities : PackedArray {
    Quantities() : PackedArray(10, sizeof(storage), storage, 0) { Clear(); }
    Quantity operator[](u32 index);

    u8 storage[662];
};

struct Stock {
    enum { Products = 31, Crops = 414, Count = 529 };
    s32 CountItems();
    // Read accepts the 445 slots with product or crop IDs. CountItems and
    // operator+= also visit the remaining 84 entries in the packed array.
    bool Read(s32* item, s32* quantity, u32 slot);
    bool HasProducts();
    bool HasCrops();
    Stock& operator+=(Stock& other);

    u8 field00[8];
    Quantities quantities;
};

s32 ProductId(u16 index);
s32 CropId(u16 index);

struct AnimalSupplies {
    AnimalSupplies& Add(s32 slot, s32 amount);
    s32 Quantity(s32 slot) const;
    s32 Item(u32 slot) const;
    s32 Find(s32 item) const;
    bool Empty() const;
    bool Depleted(s32 slot) const;

#ifndef AWL_HOST
    u8 field00[8];
#endif
    s8 counts[3];
};

s32 AnimalSupplyId(u16 index);
s32 FarmToolId(u16 index);
s32 FindAnimalSupply(s32 item);

#endif
