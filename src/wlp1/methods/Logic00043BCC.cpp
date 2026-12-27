#include "dolphin/vi.h"
#include "wlp1/MoviePlayer.h"

extern "C" {

BOOL IsFirstMovieFieldReady() {
    u32 flags = moviePlayer.video.fields;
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
