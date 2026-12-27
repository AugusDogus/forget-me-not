#include "dolphin/dvd.h"
#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/Memory.h"
#include "game/ReportRecord.h"
#include "wlp1/SaveSlot.h"

#ifdef AWL_HOST
#include "game/SaveGame.h"
#endif

extern "C" {
#ifndef AWL_HOST
extern u8* gSaveGame;
#endif
void* memcpy(void*, const void*, size_t);

void RestoreSaveSlotClock(const SaveDataManager* self, s32 slot) {
    SaveSlot::Header header;
    memcpy(&header, self->buffer + SaveSlot::Offset(self, slot), sizeof(header));
    gClock->ticks = header.ticks;
}

void TransferSavedReportTotal(SaveDataManager* manager) {
#ifdef AWL_HOST
    SerializeDigAttempts(&gSaveGame->report, manager);
#else
    u8* save = gSaveGame;
    SaveStream* stream = manager;
    SerializeDigAttempts(&Field<ReportRecord>(save, 0x14C04), stream);
#endif
}

extern BOOL movieReadPending;
extern s32 lbl_2_bss_FF8;

void CompleteMovieDvdRead(s32 result, DVDFileInfo*) {
    movieReadPending = FALSE;
    lbl_2_bss_FF8 = result;
}
}
