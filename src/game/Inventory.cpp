#include "game/Money.h"
#include "game/Rucksack.h"
#include "game/SaveDataManager.h"

template <int N> static inline void ClearSlots(s16 (&slots)[N]) {
    for (s32 i = 0; i < N; ++i) {
        slots[i] = -1;
    }
}

Rucksack::Rucksack() {
    for (s32 i = 0; i < Capacity; ++i) {
        entries[i].item = NoItem;
        entries[i].quantity = 0;
    }
    ClearSlots(page0);
    ClearSlots(page1);
    ClearSlots(page3);
    ClearSlots(page4);
    ClearSlots(page5);
    ClearSlots(page2);
    ClearSlots(page6);
    ClearSlots(page8);
}

void Money::Serialize(void* stream) {
    static_cast<SaveStream*>(stream)->Transfer(&amount.value, sizeof(amount.value));
}

void Rucksack::Serialize(void* stream) {
    SaveStream* save = static_cast<SaveStream*>(stream);
    // In the save stream page 2 follows page 5. There is no page 7.
    save->Transfer(entries, sizeof(entries));
    save->Transfer(page0, sizeof(page0));
    save->Transfer(page1, sizeof(page1));
    save->Transfer(page3, sizeof(page3));
    save->Transfer(page4, sizeof(page4));
    save->Transfer(page5, sizeof(page5));
    save->Transfer(page2, sizeof(page2));
    save->Transfer(page6, sizeof(page6));
    save->Transfer(page8, sizeof(page8));
}
