#ifndef _MUSYX_DSP_IMPORT
#define _MUSYX_DSP_IMPORT

#include "musyx/platform.h"
#if MUSY_TARGET == MUSY_TARGET_DOLPHIN
#include "musyx/musyx.h"

#ifdef __cplusplus
extern "C" {
#endif

// The DSP program is built from src/musyx/dsp with gc-audiator.
extern char dspSlave[0x19E0];
extern u16 dspSlaveLength;

#ifdef __cplusplus
}
#endif

#endif

#endif // _MUSYX_DSP_IMPORT
