#include "game/SeedMaker.h"
#include "game/CropItem.h"
#include "game/SaveDataManager.h"

SeedMaker::SeedMaker() {
    for (int i = 0; i < 12; ++i) {
        slots[i].id = 0;
        slots[i].remaining = 0;
        slots[i].quantity = 0;
    }
}

extern "C" {
u8 IsSeedMakerSlotEmpty(const SeedMaker* self, s32 index) {
    if (index < 0 || index >= 12) {
        return false;
    }
    return self->slots[index].id == 0;
}

bool IsSeedMakerSlotReady(const SeedMaker* self, s32 index) {
    return self->Ready(index);
}

s32 GetSeedMakerItem(const SeedMaker* self, s32 index) {
    if (index < 0 || index >= 12) {
        return 0;
    }
    return self->slots[index].id;
}

s16 GetSeedMakerTimeRemaining(const SeedMaker* self, s32 index) {
    if (index < 0 || index >= 12) {
        return 0;
    }
    return self->slots[index].remaining;
}

s32 GetSeedMakerProgressStage(const SeedMaker* self, s32 index) {
    if (index < 0 || index >= 12) {
        return 0;
    }
    CropItem item(self->slots[index].id);
    s32 remaining = self->slots[index].remaining;
    s16 stage = 0;
    s32 duration = item.Kind() == 1 ? 60 : 36;
    if (duration >= remaining && remaining > duration * 2 / 3) {
        stage = 1;
    } else if (duration * 2 / 3 >= remaining && remaining > duration / 3) {
        stage = 2;
    } else if (duration / 3 >= remaining && remaining >= 1) {
        stage = 3;
    }
    return stage;
}

bool StartSeedMakerSlot(SeedMaker* self, s32 index, s32 id) {
    if (index < 0 || index >= 12) {
        return false;
    }
    if (self->Empty(index)) {
        CropItem item(id);
        if (item.Empty()) {
            return false;
        }
        self->slots[index].id = id;
        if (item.Kind() == 1) {
            self->slots[index].remaining = 60;
        } else {
            self->slots[index].remaining = 36;
        }
        self->slots[index].quantity = 0;
        return true;
    }
    return false;
}

s32 SetSeedMakerOutput(SeedMaker* self, s32 item, s32 quantity, s32 index) {
    if (index < 0 || index >= 12) {
        return 0;
    }
    self->slots[index].id = item;
    self->slots[index].remaining = 0;
    self->slots[index].quantity = quantity;
    return 0;
}

bool ReadSeedMakerOutput(const SeedMaker* self, s32* id, s32* quantity, s32 index) {
    if (index < 0 || index >= 12) {
        return false;
    }
    if (self->Ready(index)) {
        *id = self->slots[index].id;
        *quantity = self->slots[index].quantity;
        return true;
    }
    return false;
}

bool AdvanceSeedMaker(SeedMaker* self) {
    bool completed = false;
    for (s32 i = 0; i < 12; ++i) {
        if (!self->Empty(i) && self->slots[i].remaining > 0) {
            --self->slots[i].remaining;
            if (self->Ready(i)) {
                ConvertSeedMakerCropToSeeds(self, &self->slots[i]);
                completed = true;
            }
        }
    }
    return completed;
}

void FinishAllSeedMakerSlots(SeedMaker* self) {
    for (s32 i = 0; i < 12; ++i) {
        if (self->slots[i].id != 0) {
            ConvertSeedMakerCropToSeeds(self, &self->slots[i]);
            self->slots[i].remaining = 0;
        }
    }
}

void ConvertSeedMakerCropToSeeds(SeedMaker*, SeedMakerSlot* slot) {
    CropItem crop(slot->id);
    s32 seed = crop.SeedId();
    slot->id = seed;
    slot->quantity = 2;
}
}

void SeedMaker::Serialize(void* stream) {
    static_cast<SaveStream*>(stream)->Transfer(slots, sizeof(slots));
}
