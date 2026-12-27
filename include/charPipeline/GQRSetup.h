#ifndef _CHARPIPELINE_GQRSETUP_H_
#define _CHARPIPELINE_GQRSETUP_H_

#include <dolphin/types.h>

#ifdef __cplusplus
extern "C" {
#endif

void GQRSetup7(u32 loadScale, u32 loadType, u32 storeScale, u32 storeType);
void GQRSetup6(u32 loadScale, u32 loadType, u32 storeScale, u32 storeType);

#ifdef __cplusplus
}
#endif

#endif
