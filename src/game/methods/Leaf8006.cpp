#include "game/Field.h"

extern "C" {

void ResetResidentScheduleFilters(void* self) { Field<u32>(self, 4) = 0; }

void QueryChildTurnToPlayerTarget(void*, void* out) {
    Field<u32>(out, 0) = 0xE;
    Field<u32>(out, 4) = 6;
}

void QueryChildWaitForPlayerTarget(void*, void* out) {
    Field<u32>(out, 0) = 0xE;
    Field<u32>(out, 4) = 6;
}

void QueryChildWaitExitTarget(void*, void* out) {
    Field<u32>(out, 0) = 0xE;
    Field<u32>(out, 4) = 5;
}

void QueryInteractiveChildPickupTarget(void*, void* out) {
    Field<u32>(out, 0) = 0xE;
    Field<u32>(out, 4) = 5;
}

void QueryInteractiveChildHoldTarget(void*, void* out) {
    Field<u32>(out, 0) = 0xE;
    Field<u32>(out, 4) = 3;
}

void QueryHeldChildReactionTarget(void*, void* out) {
    Field<u32>(out, 0) = 0xE;
    Field<u32>(out, 4) = 5;
}

void QueryInteractiveChildPutDownTarget(void*, void* out) {
    Field<u32>(out, 0) = 0xE;
    Field<u32>(out, 4) = 5;
}

s32 CheckChildInteractionDialogueInterrupt() { return 0; }

void QueryChildPickupTarget(void*, void* out) {
    Field<u32>(out, 0) = 0xE;
    Field<u32>(out, 4) = 5;
}

void QueryChildCarryTarget(void*, void* out) {
    Field<u32>(out, 0) = 0xE;
    Field<u32>(out, 4) = 3;
}

void QueryChildPutDownTarget(void*, void* out) {
    Field<u32>(out, 0) = 0xE;
    Field<u32>(out, 4) = 5;
}

} // extern "C"
