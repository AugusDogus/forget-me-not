#include "dolphin/vi.h"
#include "game/Field.h"

extern "C" {
extern u8 moviePlayer[];

BOOL IsFirstMovieFieldReady() {
    u32 flags = Field<u32>(moviePlayer, 0x88);
    if (flags & 1) {
        if (VIGetNextField() == 0) {
            return TRUE;
        }
    } else if (flags & 2) {
        if (VIGetNextField() == 1) {
            return TRUE;
        }
    } else {
        return TRUE;
    }
    return FALSE;
}
}
