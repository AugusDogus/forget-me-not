#include "game/PackedArray.h"

#ifdef AWL_HOST
#include "game/SaveGame.h"

extern "C" s32 CheckFacilityOrderAvailability(s32* facility) {
    const SaveGame* save = gSaveGame;
    u16 pending = save->statement.orders.data.flags;
    s32 active = save->upgradeOrder.state;
    bool last = !save->eventFlags.completed.Test(0x131) || save->facility3 || (pending & 8) || active == 3;
    if ((save->facility1 || (pending & 1) || active == 0) &&
        (save->facility2 || (pending & 2) || active == 1) &&
        (save->facility0 || (pending & 4) || active == 2) && last) {
        return 1;
    }
    for (s32 i = 0; i < 4; ++i) {
        if (pending & (1 << i)) {
            if (facility) *facility = i;
            return 2;
        }
    }
    if (active != 5) {
        if (facility) *facility = active;
        return 2;
    }
    return 0;
}
#else
namespace Facilities {
struct FarmData {
    u8 fields[0x1540];
    u16 pending;
    u8 fields1542[0x1A8C - 0x1542];
    s32 construction;
    u8 fields1A90[0x20A4 - 0x1A90];
    PackedArray flags;
};

struct Save {
    u8 fields[0x10000];
    FarmData data;
    u8 fields120BC[0x299A4 - 0x120BC];
    bool owned[4];

    FarmData* Farm() {
        return &data;
    }
};

extern "C" Save* gSaveGame;

inline u16 Pending(Save* save) {
    return save->data.pending;
}

extern "C" s32 CheckFacilityOrderAvailability(s32* facility) {
    Save* save = gSaveGame;
    FarmData* farm = save->Farm();
    u16 pending = Pending(save);
    bool last;
    if (farm->flags.Get(0x131)) {
        if (save->owned[3] || (pending & 8) || farm->construction == 3) {
            last = true;
        } else {
            last = false;
        }
    } else {
        last = true;
    }
    if ((save->owned[1] || (pending & 1) || farm->construction == 0) &&
        (save->owned[2] || (pending & 2) || farm->construction == 1) &&
        (save->owned[0] || (pending & 4) || farm->construction == 2) && last == true) {
        return 1;
    }
    if (pending) {
        if (facility) {
            for (s32 i = 0; i < 4; ++i) {
                if (pending & (1 << i)) {
                    *facility = i;
                    break;
                }
            }
        }
        return 2;
    }
    s32 active = save->data.construction;
    if (active != 5) {
        *facility = active;
        return 2;
    }
    return 0;
}
} // namespace Facilities
#endif
