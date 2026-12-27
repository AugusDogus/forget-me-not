#ifndef DOLPHIN_MTX_H
#define DOLPHIN_MTX_H

#include "dolphin/types.h"

typedef f32 Mtx[3][4];
typedef f32 ROMtx[4][3];
typedef f32 (*MtxPtr)[4];

struct Vec {
    f32 x, y, z;
};

struct Quaternion {
    f32 x, y, z, w;
};

extern "C" {
void C_QUATMtx(Quaternion* out, const Mtx m);
f32 PSQUATDotProduct(const Quaternion* p, const Quaternion* q);
void PSMTXMultVecSR(const Mtx m, const Vec* src, Vec* dst);
void C_MTXLookAt(Mtx m, const Vec* position, const Vec* up, const Vec* target);
void C_QUATSlerp(const Quaternion* p, const Quaternion* q, Quaternion* r, f32 t);
void C_QUATSquad(const Quaternion* p, const Quaternion* a, const Quaternion* b,
                 const Quaternion* q, Quaternion* r, f32 t);
void PSMTXReorder(const Mtx src, ROMtx dest);
void PSMTXQuat(Mtx out, const Quaternion* q);
void C_MTXOrtho(f32 projection[4][4], f32 top, f32 bottom, f32 left, f32 right, f32 nearZ, f32 farZ);
void C_MTXLightOrtho(Mtx m, f32 top, f32 bottom, f32 left, f32 right,
                     f32 scaleS, f32 scaleT, f32 transS, f32 transT);
void PSMTXIdentity(Mtx out);
void PSMTXCopy(const Mtx src, Mtx dest);
void PSMTXConcat(const Mtx a, const Mtx b, Mtx out);
void PSMTXRotRad(Mtx out, char axis, f32 radians);
void PSMTXScale(Mtx out, f32 x, f32 y, f32 z);
void PSMTXScaleApply(const Mtx src, Mtx out, f32 x, f32 y, f32 z);
void PSMTXTransApply(const Mtx src, Mtx out, f32 x, f32 y, f32 z);
u32 PSMTXInverse(const Mtx src, Mtx inv);
void PSMTXMultVec(const Mtx m, const Vec* src, Vec* dst);
void PSVECAdd(const Vec* a, const Vec* b, Vec* result);
void PSVECSubtract(const Vec* a, const Vec* b, Vec* result);
void PSVECScale(const Vec* input, Vec* result, f32 scale);
f32 PSVECDotProduct(const Vec* a, const Vec* b);
void PSVECNormalize(const Vec* input, Vec* result);
void PSVECCrossProduct(const Vec* a, const Vec* b, Vec* result);
f32 PSVECSquareMag(const Vec* v);
f32 PSVECMag(const Vec* v);
f32 PSVECSquareDistance(const Vec* a, const Vec* b);
f32 PSVECDistance(const Vec* a, const Vec* b);
}

#endif
