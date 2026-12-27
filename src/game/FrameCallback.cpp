#include "game/Frame.h"

static FrameCallback frameCallback;

void SetFrameCallback(FrameCallback callback) {
    frameCallback = callback;
}

FrameCallback GetFrameCallback() {
    return frameCallback;
}
