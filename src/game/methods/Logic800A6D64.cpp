#include "dolphin/mtx.h"

struct StickState {
    u8 pad[0x18];
    s8 x;
    s8 y;
    u8 pad1A[6];
    f32 horizontal;
    f32 vertical;
};

extern "C" {
extern StickState padCopyStatus;
double atan2(double, double);

s32 GetRidingSpeedInput() {
    Vec stick;
    stick.x = padCopyStatus.horizontal;
    stick.y = 0.0f;
    stick.z = padCopyStatus.vertical;
    if (0.0f == stick.x && 0.0f == stick.z) {
        return 0;
    }
    f32 magnitude = PSVECSquareMag(&stick);
    s32 speed;
    if (magnitude >= 0.7f * 0.7f) {
        speed = 100;
    } else if (magnitude >= 0.4f * 0.4f) {
        speed = 50;
    } else if (magnitude >= 0.05f * 0.05f) {
        speed = 30;
    } else {
        speed = 0;
    }
    if (stick.z < 0.0f && stick.x * stick.x / magnitude <= 0.0075961235f) {
        speed = -speed;
    }
    return speed;
}

s32 GetRidingTurnInput() {
    Vec stick;
    stick.x = padCopyStatus.horizontal;
    stick.y = 0.0f;
    stick.z = padCopyStatus.vertical;
    if (0.0f == stick.x && 0.0f == stick.z) {
        return 2;
    }
    f32 magnitude = PSVECSquareMag(&stick);
    if (stick.x * stick.x / magnitude >= 0.99240386f) {
        if (stick.x < 0.0f) {
            return 1;
        }
        if (stick.x > 0.0f) {
            return 0;
        }
    }
    return 2;
}

f32 GetRidingSteeringAngle() {
    f32 x = padCopyStatus.x;
    f32 y = padCopyStatus.y;
    return atan2(x, y);
}
}
