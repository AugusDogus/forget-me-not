#include "game/RoomActors.h"

struct ResidentData {
    u8 field00[0x124C4];
    ResidentSave records[33];
};

ResidentSave* SavedResident(void* data, s32 actor) {
    s32 slot = RoomActors::Slot(actor);
    if (slot == 0) {
        return NULL;
    }
    return &static_cast<ResidentData*>(data)->records[slot - 1];
}
