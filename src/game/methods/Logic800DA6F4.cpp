#include "dolphin/gx.h"
#include "game/WeatherParticles.h"
#include "game/VectorMath.h"
#include "game/Wind.h"

extern "C" {
f32 cloudRadius;
void SetupCloudRendering(void*);
void DrawCloudParticle(CloudTask*, const Particle*);
}

s32 CloudTask::Draw(u32) {
    f32 angle = GetWindDirectionAngle(&Wind::Manager::Instance()->direction);
    PSMTXRotRad(rotation, 'y', angle - 1.5707964f);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
    cloudRadius = 5.0f * SquareRoot(6500000.0f);
    SetupCloudRendering(this);
    for (Node* node = active.head.next; node != &active.tail; node = node->next) {
        DrawCloudParticle(this, node->value);
    }
    return 0;
}
