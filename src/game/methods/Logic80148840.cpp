#include "game/RoomActors.h"
#include "game/FrameEvents.h"
#include "game/Field.h"
#include "game/ResidentGifts.h"
#ifdef AWL_HOST
#include "game/SaveGame.h"
#endif

namespace ResidentProfiles {
static inline const Preferences* PreferenceAt(const Preferences* records, u32 index) {
    return &records[index];
}
} // namespace ResidentProfiles

using namespace ResidentProfiles;
extern "C" {
#ifndef AWL_HOST
extern void* gSaveGame;
#endif

void SelectResidentGiftPreferences(PreferenceView* view, s32 actor) {
    s32 slot = RoomActors::Slot(actor);
    u32 chapter = gClock->Chapter();
    const Preferences* record = residentGiftPreferences[slot].records;
    switch (slot) {
    case 0:
        view->record = NULL;
        break;
    case 1: {
#ifdef AWL_HOST
        s32 spouse = gSaveGame->spouse;
#else
        s32 spouse = Field<s32>(gSaveGame, 0x27E54);
#endif
        int index = spouse != 2 ? (spouse != 3 ? 2 : 1) : 0;
        view->record = PreferenceAt(record, childGiftRows[chapter][index]);
        break;
    }
    case 9:
        if (chapter < 2) {
            record = PreferenceAt(record, 0);
        } else {
            record = PreferenceAt(record, 1);
        }
        view->record = record;
        break;
    case 13:
        if (chapter > 0) {
            if (chapter > 1) {
                if (chapter > 2)
                    record = PreferenceAt(record, 3);
                else
                    record = PreferenceAt(record, 2);
            } else {
                record = PreferenceAt(record, 1);
            }
        }
        view->record = record;
        break;
    case 16:
        if (chapter > 2)
            record = PreferenceAt(record, 1);
        view->record = record;
        break;
    default:
        view->record = record;
        break;
    }
}
}
