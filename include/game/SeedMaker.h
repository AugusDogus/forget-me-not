#ifndef GAME_SEED_MAKER_H
#define GAME_SEED_MAKER_H

#include "dolphin/types.h"
#include "game/SaveEntry.h"

struct SeedMakerSlot {
    s16 id;
    s16 remaining;
    s16 quantity;
};

struct SeedMaker : virtual SaveEntry {
    SeedMaker();
    virtual ~SeedMaker() {}
    virtual void Serialize(void*);
    SeedMakerSlot slots[12];

    bool Empty(s32 index) const {
        if (index < 0 || index >= 12) {
            return false;
        }
        if (slots[index].id == 0) {
            return true;
        }
        return false;
    }

    bool Ready(s32 index) const {
        if (slots[index].remaining <= 0 && slots[index].id != 0) {
            return true;
        }
        return false;
    }
};

extern "C" {
u8 IsSeedMakerSlotEmpty(const SeedMaker* maker, s32 index);
bool IsSeedMakerSlotReady(const SeedMaker* maker, s32 index);
s32 GetSeedMakerItem(const SeedMaker* maker, s32 index);
s16 GetSeedMakerTimeRemaining(const SeedMaker* maker, s32 index);
s32 GetSeedMakerProgressStage(const SeedMaker* maker, s32 index);
bool StartSeedMakerSlot(SeedMaker* maker, s32 index, s32 item);
s32 SetSeedMakerOutput(SeedMaker* maker, s32 item, s32 quantity, s32 index);
bool ReadSeedMakerOutput(const SeedMaker* maker, s32* id, s32* quantity, s32 index);
bool AdvanceSeedMaker(SeedMaker* maker);
void FinishAllSeedMakerSlots(SeedMaker* maker);
void ConvertSeedMakerCropToSeeds(SeedMaker*, SeedMakerSlot* slot);
}

#endif
