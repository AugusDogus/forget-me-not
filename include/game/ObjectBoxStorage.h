#ifndef GAME_OBJECT_BOX_STORAGE_H
#define GAME_OBJECT_BOX_STORAGE_H

#include "game/Virtual.h"
#include "game/Item.h"

struct BoxStream {
    virtual ~BoxStream() {}
    virtual void Transfer(void* data, u32 size) = 0;
};

#ifdef AWL_HOST
#include "game/ItemBox.h"
// All native callers use the class that owns the storage and its virtual bases.
typedef ItemBox ObjectBoxStorage;
typedef CollectionBox SpecialItemBox;
#else
// The console object holds a base pointer followed by its primary vtable.
struct BoxBase : VirtualPrefix<4> {
    virtual ~BoxBase() {}
};

struct ObjectBoxStorage : BoxBase {
    virtual void Clear();
    virtual bool Empty() const;
    virtual bool HasSpace() const;
    virtual bool CanChange(s32 item, s32 amount) const;
    virtual bool HasItem(s32 item) const;
    virtual u32 Count() const;
    virtual s32 Quantity(s32 item) const;
    virtual s32 FindSlot(s32 item) const;
    virtual s32 OccupiedSlot(s32 ordinal) const;
    virtual bool Change(s32 item, s32 amount, s32 slot);
    virtual void Read(s32* item, s32* quantity, u32 slot) const;
    virtual void Swap(u32 first, u32 second);
    virtual u32 Limit() const;
    virtual u32 Capacity() const;
    virtual void Transfer(BoxStream* stream);

    const ItemSlot* Find(s32 item) const;
    s32 TakeRandom();

    u32 limit;
    u32 capacity;
    ItemSlot* entries;
};

struct SpecialItemBox : ObjectBoxStorage {
    u8 collected[4];
};
#endif

#endif
