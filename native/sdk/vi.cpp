#include "sdk/vi.h"

#include "dolphin/gx/GXStruct.h"
#include "sdk/ai.h"
#include "sdk/aram.h"
#include "sdk/card.h"
#include "sdk/dvd.h"
#include "sdk/gx.h"
#include "sdk/musyx.h"
#include "sdk/os.h"

#include <utility>

namespace {

struct Display {
    void* buffer{};
    VITVMode mode{VI_TVMODE_NTSC_INT};
    u16 yOrigin{};
    bool black{true};
};

// VIFlush snapshots changes. A later VISetNextFrameBuffer must not alter
// what the pending retrace will latch.
Display staged, flushed, shown;
bool bufferChanged, pendingFlip;
VIRetraceCallback before, after;
awl::vi::Callbacks hooks;
awl::vi::Frame frame;

} // namespace

namespace awl::vi {

void configure(Callbacks callbacks) {
    hooks = std::move(callbacks);
}

void retrace() {
    ++frame.retraces;
    aram::pump();
    card::pump();
    dvd::pump();
    ai::retrace();
    musyx::pump();
    if (before) before(frame.retraces);
    shown = flushed;
    if (std::exchange(pendingFlip, false) && shown.buffer) {
        gx::present(shown.buffer);
        ++frame.flips;
    }
    if (after) after(frame.retraces);
}

PadInput readPad() {
    return hooks.input ? hooks.input(frame.number) : PadInput{};
}

bool black() { return shown.black; }

void finishFrame(const PadState& pad) {
    frame.pad = pad;
    ++frame.number;
    if (hooks.frame) hooks.frame(frame);
}

} // namespace awl::vi

extern "C" {

void VIInit() {}

void VIConfigure(const GXRenderModeObj* mode) {
    awl::gx::configureDisplay(mode->fbWidth, mode->efbHeight);
    staged.mode = mode->viTVmode;
    staged.yOrigin = mode->viYOrigin;
}

void VISetBlack(BOOL black) { staged.black = black != 0; }

void VISetNextFrameBuffer(void* buffer) {
    staged.buffer = buffer;
    bufferChanged = true;
}

void VIFlush() {
    flushed = staged;
    pendingFlip |= std::exchange(bufferChanged, false);
}

void* VIGetNextFrameBuffer() { return flushed.buffer; }
void* VIGetCurrentFrameBuffer() { return shown.buffer; }

VIRetraceCallback VISetPreRetraceCallback(VIRetraceCallback callback) {
    return std::exchange(before, callback);
}

VIRetraceCallback VISetPostRetraceCallback(VIRetraceCallback callback) {
    return std::exchange(after, callback);
}

u32 VIGetRetraceCount() {
    awl::os::poll();
    return frame.retraces;
}

void VIWaitForRetrace() { awl::os::waitForRetrace(); }

u32 VIGetNextField() { return (frame.retraces ^ staged.yOrigin) & 1; }

u32 VIGetTvFormat() {
    const u32 format = shown.mode >> 2;
    if (format == VI_DEBUG || format == VI_GCA) return VI_NTSC;
    return format == VI_DEBUG_PAL ? VI_PAL : format;
}

} // extern "C"
