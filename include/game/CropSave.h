#ifndef GAME_CROP_SAVE_H
#define GAME_CROP_SAVE_H

#include "game/SaveRecord.h"
#include "game/Task.h"

struct CropSaveFlags : BitMask<2> {
    CropSaveFlags() {
        Clear();
    }

    CropSaveFlags(const CropSaveFlags& source) {
        Copy(source);
    }

#ifdef AWL_HOST
    PriorityBit operator[](u32 index) {
        return PriorityBit(PackedArray::operator[](index));
    }
#else
    PriorityBit operator[](u32 index);
#endif
};

struct CropSlotData {
    s8 type;
    u8 location;
    u16 age;
};

struct CropSlot : CropSlotData {
    CropSlot();
    virtual ~CropSlot();
};

struct CropSave : SaveRecord {
    CropSave();
    virtual ~CropSave();
    virtual void Transfer(void*);

    s16 seed;
    s8 stage;
    u8 field07;
    u8 field08;
    u16 water;
    u16 fertilizer;
    u32 stageProgress;
    u32 growth;
    u32 progress7;
    u16 timer8;
    u16 timer9;
    u8 tick;
    u8 field21;
    CropSaveFlags flags;
    CropSaveFlags previous;
    CropSlot slots[32];

    // The first proxy writes back on destruction. Read the stored bit through a new proxy.
    bool Assign(u32 index, bool enabled) {
        flags[index].Assign(enabled);
        return flags[index].value != 0;
    }

#ifdef AWL_HOST
    s32 FruitValue() const { return flags.Get(2) ? 2 : 0; }
#endif

    s16 Seed() const {
        return seed;
    }
};

#endif
