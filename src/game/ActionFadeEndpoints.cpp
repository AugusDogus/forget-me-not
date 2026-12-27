#include "dolphin/gx/GXStruct.h"

// Each state keeps its own opaque endpoint. ScreenColors.c holds the transparent endpoints.
extern const GXColor actionFadeBlack = {0, 0, 0, 255};
extern const GXColor actionHoldBlack = {0, 0, 0, 255};
extern const GXColor itemFadeToBlack = {0, 0, 0, 255};
extern const GXColor itemFadeFromBlack = {0, 0, 0, 255};
extern const GXColor viewFadeToBlack = {0, 0, 0, 255};
extern const GXColor viewFadeFromBlack = {0, 0, 0, 255};
extern const GXColor longFadeBlack = {0, 0, 0, 255};
extern const GXColor actionPointFadeBlack = {0, 0, 0, 255};
extern const GXColor quickFadeToBlack = {0, 0, 0, 255};
extern const GXColor quickFadeFromBlack = {0, 0, 0, 255};
extern const GXColor placementFadeToBlack = {0, 0, 0, 255};
extern const GXColor placementFadeFromBlack = {0, 0, 0, 255};
extern const GXColor eventFadeBlack = {0, 0, 0, 255};
extern const GXColor doorFadeBlack = {0, 0, 0, 255};
