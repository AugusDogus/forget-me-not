#include "game/WeatherParticles.h"
#include "dolphin/gx.h"
#include "game/DisplayList.h"
#include "game/List.h"
#include "game/TevSetup.h"

RainTask::RainTask(ObjectDrop* parent) : parent(parent) {}

RainTask::~RainTask() {}

extern "C" {
bool UpdateRainParticle(RainTask*, Particle*);

void DCInvalidateRange(void*, u32);
void BeginDisplayListRecording(void*, u32);
u32 EndDisplayListRecording();
u8* TryAcquireDropDisplayList(void*);
u32 GetDropDisplayListSize(void*);
void SetupRainRendering(void*);
void DrawRainParticle(RainTask*, const Particle*);
}

void RainTask::Update() {
    Node* tail = &active.tail;
    Node* node = active.head.next;
    while (node != tail) {
        if (UpdateRainParticle(this, node->value)) {
            Node* expired = node;
            node = node->next;
            Release(expired);
        } else {
            node = node->next;
        }
    }
    if (active.head.next != tail) {
        gTasks->DrawQueue::Register(this, 0x8001);
    }
}

s32 RainTask::Draw(u32) {
    void* buffer = TryAcquireDropDisplayList(parent);
    u32 size = GetDropDisplayListSize(parent);
    if (buffer == NULL) {
        return 0;
    }

    GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_CLEAR);
    SetupRainRendering(this);
    DCInvalidateRange(buffer, size);
    BeginDisplayListRecording(buffer, size);
    for (Node* node = active.head.next; node != &active.tail; node = node->next) {
        DrawRainParticle(this, node->value);
    }
    u32 length = EndDisplayListRecording();
    GXCallDisplayList(buffer, length);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    SetStageSwap(GX_TEVSTAGE0, GX_TEV_SWAP0, GX_TEV_SWAP0);
    return 0;
}
