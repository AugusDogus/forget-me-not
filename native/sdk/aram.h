#pragma once

#include "dolphin/arq.h"

namespace awl::aram {
// Deliver pending DMA completions on the cooperative SDK thread.
void pump();
}

extern "C" {
u32 ARInit(u32* stack, u32 count);
void ARQInit();
u32 ARQGetChunkSize();
u32 ARGetDMAStatus();
}
