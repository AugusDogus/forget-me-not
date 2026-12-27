#include "game/ScreenEffect.h"
#include "game/Curve.h"

extern "C" void DrawBlackoutOverlay(f32 amount);

const CurvePoint blurCurve[] = {
    {0.0f, 0.0f}, {8.0f, 0.5f}, {8.0f, 1.0f}, {0.0f, 1.5f},
};

const CurvePoint blackoutCurve[] = {
    {0.0f, 0.0f}, {8.0f, 0.5f}, {1.0f, 1.0f}, {8.0f, 1.5f}, {16.0f, 3.0f},
};

const CurvePoint shadeCurve[] = {
    {0.0f, 0.0f}, {0.0f, 3.0f}, {1.0f, 4.0f},
};

BlurEffect::BlurEffect() {
    blur.active = false;
    active = false;
}

BlurEffect::~BlurEffect() {
    Stop();
}

void BlurEffect::Start() {
    if (!active) {
        active = true;
        blur.Start();
        frame = 0;
    }
}

void BlurEffect::Stop() {
    if (active) {
        active = false;
        blur.Stop();
    }
}

s32 BlurEffect::BeginUpdate(u32) {
    gTasks->DrawQueue::Register(this, 0xCFFD);
    return 0;
}

s32 BlurEffect::Draw(u32) {
    if (active) {
        int level = SampleCurve(blurCurve, 4, frame / 30.0f);
        blur.Draw(level);
        ++frame;
    }
    return 0;
}

bool BlurEffect::Finished() const {
    return frame >= 45.0f;
}

BlackoutEffect::BlackoutEffect() {
    blur.active = false;
    active = false;
}

BlackoutEffect::~BlackoutEffect() {
    Stop();
}

void BlackoutEffect::Start() {
    if (!active) {
        active = true;
        blur.Start();
        frame = 0;
    }
}

void BlackoutEffect::Stop() {
    if (active) {
        active = false;
        blur.Stop();
    }
}

s32 BlackoutEffect::BeginUpdate(u32) {
    gTasks->DrawQueue::Register(this, 0xCFFD);
    return 0;
}

s32 BlackoutEffect::Draw(u32) {
    if (active) {
        int level = SampleCurve(blackoutCurve, 5, frame / 30.0f);
        f32 shade = SampleCurve(shadeCurve, 3, frame / 30.0f);
        blur.Draw(level);
        DrawBlackoutOverlay(shade);
        ++frame;
    }
    return 0;
}

bool BlackoutEffect::Finished() const {
    return frame >= 120.0f;
}
