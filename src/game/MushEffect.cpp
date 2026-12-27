#include "game/ScreenEffect.h"
#include "game/CaptureTexture.h"
#include "game/Memory.h"

static char mushSource[] = "ScreenEffectMush.cpp";

MushEffect::MushEffect() {
    blur.active = false;
    active = false;
}

MushEffect::~MushEffect() {
    Stop();
}

void MushEffect::Start() {
    if (!active) {
        active = true;
        texture = new (mushSource, 228) CaptureTexture(320, 224, GX_TF_RGB5A3, GX_CLAMP, GX_NEAR);
        frame = 0;
        blur.Start();
    }
}

void MushEffect::Stop() {
    if (active) {
        active = false;
        delete texture;
        blur.Stop();
    }
}

s32 MushEffect::BeginUpdate(u32) {
    gTasks->DrawQueue::Register(this, 0xCFFD);
    return 0;
}

bool MushEffect::Finished() const {
    return true;
}
