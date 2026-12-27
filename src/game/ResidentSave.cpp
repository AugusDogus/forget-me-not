#include "game/RoomActors.h"

#ifdef AWL_HOST
#include "game/SaveGame.h"
#else
struct ResidentData {
    u8 field00[0x124C4];
    ResidentSave records[33];
};
#endif

ResidentSave* SavedResident(void* data, s32 actor) {
    s32 slot = RoomActors::Slot(actor);
    if (slot == 0) {
        return NULL;
    }
#ifdef AWL_HOST
    return &static_cast<SaveGame*>(data)->residents[slot - 1];
#else
    return &static_cast<ResidentData*>(data)->records[slot - 1];
#endif
}
