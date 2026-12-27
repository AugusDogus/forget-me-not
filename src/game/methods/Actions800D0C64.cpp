#include "game/Field.h"
#include "game/states/AnimalStates800D0F9C.h"

struct CropLedger;

extern "C" {
s32 AdvanceLargeAnimalState(AnimalStates800D0F9C*);

s32 AdvanceCowInteractionOnCue(AnimalStates800D0F9C* cow, StateEvent* event) {
    if (event->kind != 0x1C) {
        return 3;
    }
    AdvanceLargeAnimalState(cow);
    return 0;
}

s32 AdvanceCowCareOnCue(AnimalStates800D0F9C* cow, StateEvent* event) {
    if (event->kind != 0x1C) {
        return 3;
    }
    AdvanceLargeAnimalState(cow);
    return 1;
}

void TickCropLedgerCooldown(CropLedger* ledger, u32 events) {
    if (events & 4) {
        s32& timer = Field<s32>(ledger, 0xA4);
        if (timer > 0) {
            --timer;
        }
    }
}
}
