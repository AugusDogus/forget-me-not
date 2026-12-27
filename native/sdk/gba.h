#pragma once

#include "dolphin/types.h"

extern "C" {
void GBAInit();
s32 GBAGetStatus(s32 channel, u8* status);
s32 GBAReset(s32 channel, u8* status);
s32 GBARead(s32 channel, u8* data, u8* status);
s32 GBAWrite(s32 channel, u8* data, u8* status);
}
