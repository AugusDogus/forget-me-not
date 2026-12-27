#include "dolphin/types.h"

// The movie mixer multiplies each sample by this gain, then shifts by 15.
// The 128 volume levels follow a quadratic curve with unity gain at 127.
#define GAIN(level) (32768u * (level) * (level) / (127u * 127u))
#define GAIN_ROW(first)                                                                            \
    GAIN(first), GAIN(first + 1), GAIN(first + 2), GAIN(first + 3),                                 \
    GAIN(first + 4), GAIN(first + 5), GAIN(first + 6), GAIN(first + 7)

extern "C" {
u16 movieVolumeTable[128] = {
    GAIN_ROW(0), GAIN_ROW(8), GAIN_ROW(16), GAIN_ROW(24),
    GAIN_ROW(32), GAIN_ROW(40), GAIN_ROW(48), GAIN_ROW(56),
    GAIN_ROW(64), GAIN_ROW(72), GAIN_ROW(80), GAIN_ROW(88),
    GAIN_ROW(96), GAIN_ROW(104), GAIN_ROW(112), GAIN_ROW(120),
};
}

#undef GAIN_ROW
#undef GAIN
