#pragma once

#include "dolphin/mtx.h"

// Additional entry points declared locally by the game.
using Mtx44 = f32[4][4];
extern "C" {
void C_MTXFrustum(Mtx44 out, f32 top, f32 bottom, f32 left, f32 right, f32 nearZ, f32 farZ);
void C_MTXPerspective(Mtx44 out, f32 fovY, f32 aspect, f32 nearZ, f32 farZ);
void C_MTXLightPerspective(Mtx out, f32 fovY, f32 aspect, f32 scaleS, f32 scaleT,
                           f32 transS, f32 transT);
void PSMTXTrans(Mtx out, f32 x, f32 y, f32 z);
void PSMTXTranspose(const Mtx src, Mtx out);
void PSMTXMultVecArray(const Mtx m, const Vec* src, Vec* dst, u32 count);
}
