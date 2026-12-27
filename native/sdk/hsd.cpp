#include "sdk/vi.h"

#include "dolphin/pad.h"
#include "hsd/Controller.h"
#include "sdk/math_runtime.h"
#include "sdk/os.h"

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstring>
#include <math.h>
#include <vector>

// Reuse the recovered controller library with the host's fixed-width Dolphin
// types. Its internal PadLibData and pointer-bearing lists differ on LP64.
#define COMMON_H
namespace hal {
#include "sysdolphin/baselib/controller.h"

constexpr int PAD_CHANMAX = 4;
BOOL OSGetResetSwitchState() { return OSGetResetButtonState(); }
double __frsqrte(double x) { return ::__frsqrte(x); }
double atan2(double y, double x) { return AwlGameAtan2(y, x); }

u16 rumbleOp(u16 command) {
    return std::endian::native == std::endian::little ? command & 7 : command >> 13;
}

u16 rumbleFrames(u16 command) {
    return std::endian::native == std::endian::little ? command >> 3 : command & 0x1fff;
}

#define HSD_PadADConvert HSD_PadADConvertAWL
#include "../../libs/bloodyroar/src/sysdolphin/baselib/adc.c"
#undef HSD_PadADConvert
#include "hsd.inc"
#include "../../libs/bloodyroar/src/sysdolphin/baselib/pad.c"
} // namespace hal
#undef COMMON_H

namespace {

// Only the contiguous configuration bytes are shared. Never write a native
// pointer into the game's 32-byte RumbleEntry storage.
std::vector<hal::HSD_PadRumbleListData> motors;
std::vector<hal::HSD_PadData> samples;
bool motorRunning;
constexpr auto settingsSize = offsetof(hal::PadLibData, rumble_info) -
                              offsetof(hal::PadLibData, repeat_start);
static_assert(offsetof(PadLibData, repeatStart) == offsetof(hal::PadLibData, repeat_start));
static_assert(offsetof(PadLibData, threshold) == offsetof(hal::PadLibData, adc_th_lr));
static_assert(offsetof(PadLibData, stickScale) == offsetof(hal::PadLibData, scale_stick));
static_assert(offsetof(PadLibData, repeatStart) + settingsSize <= sizeof(PadLibData));
static_assert(sizeof(awl::PadState) == 0x44);
static_assert(offsetof(awl::PadState, stickX) == offsetof(hal::HSD_PadStatus, nml_stickX));
static_assert(offsetof(awl::PadState, error) == offsetof(hal::HSD_PadStatus, err));

s8 stick(float axis) {
    return std::isfinite(axis) ? static_cast<s8>(std::round(std::clamp(axis, -1.f, 1.f) * 82)) : 0;
}

u8 trigger(float axis) {
    return std::isfinite(axis) ? static_cast<u8>(std::round(std::clamp(axis, 0.f, 1.f) * 255)) : 0;
}

} // namespace

bool awl::padMotorRunning() { return motorRunning; }

extern "C" {

PadLibData HSD_PadLibData;
awl::PadState padStatus[4], padCopyStatus[4];

BOOL PADReset(u32 mask) {
    if (mask & PAD_CHAN0_BIT) motorRunning = false;
    return TRUE;
}
BOOL PADInit() { return PADReset(PAD_CHAN0_BIT); }
BOOL PADRecalibrate(u32 mask) { return PADReset(mask); }
void PADControlMotor(s32 channel, u32 command) {
    if (channel == 0) motorRunning = command == PAD_MOTOR_RUMBLE;
}

u32 PADRead(PADStatus* pads) {
    const auto input = awl::vi::readPad();
    pads[0] = {static_cast<u16>(input.buttons & awl::PadPhysicalMask),
               stick(input.stickX), stick(input.stickY), stick(input.cStickX), stick(input.cStickY),
               trigger(input.triggerL), trigger(input.triggerR), 0, 0, PAD_ERR_NONE};
    for (int i = 1; i < 4; ++i) {
        pads[i] = {};
        pads[i].err = PAD_ERR_NO_CONTROLLER;
    }
    return PAD_CHAN0_BIT;
}

static void publishStatus() {
    for (int i = 0; i < 4; ++i) {
        padStatus[i] = std::bit_cast<awl::PadState>(hal::HSD_PadMasterStatus[i]);
        padCopyStatus[i] = std::bit_cast<awl::PadState>(hal::HSD_PadCopyStatus[i]);
    }
}

void HSD_PadInit(u8 count, PadSample* queue, u16 rumbleCount, RumbleEntry*) {
    samples.resize(count);
    motors.resize(rumbleCount);
    hal::HSD_PadInit(count, samples.data(), rumbleCount, rumbleCount ? motors.data() : nullptr);
    HSD_PadLibData = {};
    HSD_PadLibData.queueState[0] = count;
    HSD_PadLibData.queue = queue;
    std::memcpy(&HSD_PadLibData.repeatStart, &hal::HSD_PadLibData.repeat_start, settingsSize);
    publishStatus();
}

void HSD_PadRenewStatus() {
    std::memcpy(&hal::HSD_PadLibData.repeat_start, &HSD_PadLibData.repeatStart, settingsSize);
    hal::HSD_PadRenewStatus();
    publishStatus();
    awl::vi::finishFrame(padCopyStatus[0]);
}

void HSD_PadReset() { hal::HSD_PadReset(); }
void HSD_PadRumbleRemoveAll() { hal::HSD_PadRumbleRemoveAll(); }
s32 HSD_PadRumbleAdd(u8 port, s32 id, s32 frame, u8 priority, void* commands) {
    if (port >= 4 || !commands) return 0;
    return hal::HSD_PadRumbleAdd(port, id, frame, priority, commands);
}

} // extern "C"
