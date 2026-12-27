#ifndef GAME_DIALOGUE_PROMPT_H
#define GAME_DIALOGUE_PROMPT_H

#include "dolphin/types.h"

// Many scene modules hold only an opaque pointer to the dialogue window.
// The final argument is a function pointer even when the caller passes zero.
extern "C" bool TryOpenDialogueWindow(void* window, s32 mode, s32 group, u32 index, s32 speaker,
                                      s32 y, u8 flags, void (*callback)(u32));

#endif
