#ifndef GAME_RESIDENT_RECORD_H
#define GAME_RESIDENT_RECORD_H

#include "game/ResidentRecordData.h"

extern "C" {
s32 SetSavedResidentTaskType(ResidentRecord*, s32);
u32 SetResidentEnergy(ResidentRecord*, u32);
u8 SetResidentMood(ResidentRecord*, s32);
ResidentRecord* IncrementResidentTalkCount(ResidentRecord*);
s16 SetResidentReceivedItem(ResidentRecord*, s16);
void ResetDailyResidentRecord(ResidentRecord*);
}

#endif
