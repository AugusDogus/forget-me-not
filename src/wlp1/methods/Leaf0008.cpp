#include "wlp1/SaveSlot.h"

extern "C" {

void OnDreamDayChange() {}

s32 BeforeCardFileResetPrompt(SaveDataManager*) { return 0; }

s32 GetSaveHeaderBlockOffset() { return SaveSlot::BlockSize; }

u8* GetSaveHeaderBlock(const SaveDataManager* self) {
    return self->buffer + SaveSlot::BlockSize;
}

} // extern "C"
