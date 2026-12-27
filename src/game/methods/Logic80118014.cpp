#include "game/Field.h"
#include "game/Random.h"
#include "game/Rucksack.h"

#ifdef AWL_HOST
#include "game/DialogueProfile.h"
#include "game/SaveGame.h"

static inline Rucksack& Bag() {
    return gSaveGame->rucksack;
}
#else
struct GiftPreferences {
    explicit GiftPreferences(s32 actor);

    virtual ~GiftPreferences() {}

    u8 HasTrait(s32 trait) const;
    u8 FirstList(s32 item) const;
    u8 SecondList(s32 item) const;
    u8 ThirdList(s32 item) const;
    u8 FourthList(s32 item) const;

    const void* data;
};

extern "C" void* gSaveGame;

static inline Rucksack& Bag() {
    return Field<Rucksack>(gSaveGame, 0x50);
}
#endif

extern "C" u8 HasPreferredGiftInRucksack(s32 actor) {
    u32 count = Bag().Count(0);
    for (u32 index = 0; index < count; ++index) {
        s32 quantity;
        s32 item;
        Bag().Read(&item, &quantity, 0, index);
        if (GiftPreferences(actor).FirstList(item) != 0) {
            return 1;
        }
        if (GiftPreferences(actor).ThirdList(item) != 0) {
            return 1;
        }
    }
    return 0;
}

static inline u8 AllOnBothLists(s32 actor) {
    u32 count = Bag().Count(0);
    for (u32 index = 0; index < count; ++index) {
        s32 quantity;
        s32 item;
        Bag().Read(&item, &quantity, 0, index);
        if (GiftPreferences(actor).SecondList(item) == 0) {
            return 0;
        }
        if (GiftPreferences(actor).FourthList(item) == 0) {
            return 0;
        }
    }
    return 1;
}

static inline u32 RandomThreshold(const u32& low, const u32& high) {
    return low + NextRandom() % (high - low + 1);
}

extern "C" s32 SelectResidentOfferItem(s32 actor, u8 mode) {
    u32 count;
    s32 quantity;
    s32 item;
    s32 held;
    u32 checked;
    s32 index;

    checked = 0;
    count = Bag().Count(0);
#ifdef AWL_HOST
    held = gSaveGame->player.item;
#else
    held = Field<s32>(gSaveGame, 0x11CC4);
#endif
    item = 0;
    if (static_cast<s32>(count) >= 1 || held) {
        switch (mode) {
        case 1:
            if (held && GiftPreferences(actor).ThirdList(held) != 0) {
                item = held;
            } else if (static_cast<s32>(count) >= 1) {
                if (HasPreferredGiftInRucksack(actor)) {
                    index = RandomThreshold(1, count) - 1;
                    for (;;) {
                        Bag().Read(&item, &quantity, 0, index);
                        if (GiftPreferences(actor).FirstList(item) == 0 &&
                            GiftPreferences(actor).ThirdList(item) == 0) {
                            item = 0;
                            if (++index >= count) {
                                index = 0;
                            }
                            if (++checked >= count) {
                                break;
                            }
                        } else {
                            break;
                        }
                    }
                } else if (AllOnBothLists(actor)) {
                    index = RandomThreshold(1, count) - 1;
                    Bag().Read(&item, &quantity, 0, index);
                } else {
                    index = RandomThreshold(1, count) - 1;
                    for (;;) {
                        Bag().Read(&item, &quantity, 0, index);
                        // Both fallback searches check the held item after reading the bag slot.
                        if (GiftPreferences(actor).SecondList(held) != 0 ||
                            GiftPreferences(actor).FourthList(held) != 0) {
                            item = 0;
                            if (++index >= count) {
                                index = 0;
                            }
                            if (++checked >= count) {
                                break;
                            }
                        } else {
                            break;
                        }
                    }
                }
            }
            break;
        case 2:
            if (held && GiftPreferences(actor).FourthList(held) == 0) {
                item = held;
            } else if (static_cast<s32>(count) >= 1) {
                if (AllOnBothLists(actor)) {
                    index = RandomThreshold(1, count) - 1;
                    Bag().Read(&item, &quantity, 0, index);
                } else {
                    index = RandomThreshold(1, count) - 1;
                    for (;;) {
                        Bag().Read(&item, &quantity, 0, index);
                        if (GiftPreferences(actor).SecondList(held) != 0 ||
                            GiftPreferences(actor).FourthList(held) != 0) {
                            item = 0;
                            if (++index >= count) {
                                index = 0;
                            }
                            if (++checked >= count) {
                                break;
                            }
                        } else {
                            break;
                        }
                    }
                }
            }
            break;
        default:
            if (static_cast<s32>(count) < 1) {
                item = held;
            } else {
                index = RandomThreshold(1, count) - 1;
                Bag().Read(&item, &quantity, 0, index);
            }
            break;
        }
    } else {
        item = 0;
    }
    return item;
}
