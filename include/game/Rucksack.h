#ifndef GAME_RUCKSACK_H
#define GAME_RUCKSACK_H

#include "game/Item.h"
#include "game/SaveEntry.h"

struct Rucksack : virtual SaveEntry {
    enum { Capacity = 350, NoPage = 9 };

    typedef ItemSlot Entry;

    Rucksack();
    virtual void Serialize(void*);
    virtual ~Rucksack() {}

    bool Empty() const;
    bool HasSpace() const;
    static s32 PageForGroup(u32 group);
    bool CanChange(s32 item, s32 amount) const;
    bool HasItem(s32 item) const;
    s32 Quantity(s32 item) const;
    bool Change(s32 item, s32 amount, s32 slot = -1);
    bool ChangeAt(s32 item, s32 amount, s32 slot, s32 page, s32 position);
    void Read(s32* item, s32* quantity, u32 page, u32 position) const;
    void Swap(u32 page, u32 a, u32 b);
    const Entry* Find(s32 item) const;
    s32 FindSlot(s32 item) const;
    s32 FindPosition(s32 item, u32 page) const;
    s32 Slot(u32 page, u32 position) const;
    void Insert(s32 slot, s32 page, s32 position);
    void Remove(s32 slot);
    u32 Size(u32 page) const;
    s32 Count(u32 page) const;
    void UpgradeTools();

    Entry entries[Capacity];
    // Page entries are indices into entries, with -1 for an empty position.
    s16 page0[350];
    s16 page1[350];
    s16 page3[225];
    s16 page4[50];
    s16 page5[75];
    s16 page2[350];
    s16 page6[125];
    s16 page8[350];

private:
    void Page(u32 page, const s16*& slots, s32& size) const;
};

bool HasTool(s32 item);

#endif
