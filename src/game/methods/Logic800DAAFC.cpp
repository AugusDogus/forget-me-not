#include "dolphin/gx.h"
#include "game/Camera.h"
#include "game/DayTimer.h"
#include "game/WeatherPoolInit.h"
#include "dolphin/mtx.h"

extern "C" {
void PSMTXTrans(Mtx, f32, f32, f32);
Vec* GetHorizontalCameraPosition(DayTimer*, Vec*);

void SetupCloudRendering(void*) {
    Mtx matrix;
    Vec position;
    GetHorizontalCameraPosition(gDayTimer, &position);
    PSMTXTrans(matrix, position.x, position.y, position.z);
    PSMTXConcat(gCamera->View(), matrix, matrix);
    GXLoadPosMtxImm(matrix, GX_PNMTX0);
    GXSetCurrentMtx(GX_PNMTX0);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
}

extern const f32 cloudDensity[] = {0.0f, 0.2f, 0.5f, 1.0f, 1.0f, 1.0f};
}

void CloudTask::Configure(const WeatherSettings* settings) {
    u32 end = static_cast<u32>(50.0f * cloudDensity[settings->end]);
    u32 start = static_cast<u32>(50.0f * cloudDensity[settings->start]);
    SetCounts(start, end, settings->offset, settings->duration);
}

ParticleNode::ParticleNode() : ListNode<Particle>(&particle) {}

ParticlePool::~ParticlePool() {
    Clear();
}

ParticlePool cloudPool;
