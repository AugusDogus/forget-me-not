#include "game/Field.h"
#ifdef AWL_HOST
#include "game/ConsoleMovie.h"
#endif
#include "game/Memory.h"
#include "game/ScreenEffect.h"
#include "wlp1/SaveSlot.h"

#ifndef AWL_HOST
struct MovieExitState {
    s32 scene, mode, field08, field0C, field10, field14;
};
#endif

extern "C" {
extern void* gRuntimeState;

#ifdef AWL_HOST
s32 FinishDreamMovie(ConsoleMovie::Movie* self) {
    gScreenEffects->Stop(2);
    self->finished = true;
    self->next.scene = 14;
    self->next.mode = 32;
    self->next.arg0 = 0;
    Field<ConsoleMovie::Transition>(gRuntimeState, sizeof(void*)) = self->next;
#else
s32 FinishDreamMovie(void* self) {
    gScreenEffects->Stop(2);
    Field<bool>(self, 0xC0) = true;
    Field<s32>(self, 0xA8) = 14;
    Field<s32>(self, 0xAC) = 32;
    Field<s32>(self, 0xB4) = 0;
    Field<MovieExitState>(gRuntimeState, 4) = Field<MovieExitState>(self, 0xA8);
#endif
    return 0;
}
}

extern "C" void* memset(void*, int, size_t);

SaveDataManager::SaveDataManager() : buffer(NULL), cursor(NULL) {
#ifdef AWL_HOST
    // SetCardIcons updates only the low three bits of the banner format.
    cardStatus.bannerFormat = 0;
#endif
    buffer = new ("SaveDataManager.cpp", 99) u8[SaveSlot::FileSize];
    memset(buffer, 0, SaveSlot::FileSize);
    header.checksum = 0;
    header.usedSlots = header.fields[0] = header.fields[1] = 0;
    header.sequence = 1;
    header.slots[0] = 0;
    header.slots[1] = 1;
    header.flags = 0;
    MeasureSaveSlotSize(this);
    InitializeSaveCrcTable(this);
}
