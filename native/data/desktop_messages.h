#pragma once

#include "dolphin/types.h"

namespace awl {
void setDesktopMessages(bool enabled);
const u8* desktopMessage(u8 bank, u32 index, const u8* original);
}
