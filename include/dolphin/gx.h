#ifndef DOLPHIN_GX_H
#define DOLPHIN_GX_H

#include "dolphin/gx/GXFrameBuffer.h"
#include "dolphin/gx/GXGeometry.h"
#include "dolphin/gx/GXGet.h"
#include "dolphin/gx/GXManage.h"
#include "dolphin/gx/GXPixel.h"
#include "dolphin/gx/GXTev.h"
#include "dolphin/gx/GXTexture.h"
#include "dolphin/gx/GXTransform.h"

#ifdef __cplusplus
extern "C" {
#endif

void __GXSetIndirectMask(u32 mask);
void GXSetDrawSync(u16 token);
u16 GXReadDrawSync(void);
void GXSetProjectionv(const f32* projection);

#ifdef __cplusplus
}
#endif

#endif
