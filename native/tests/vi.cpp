#include "dolphin/gx/GXStruct.h"
#include "hsd/Controller.h"
#include "sdk/vi.h"

#include <cstdio>
#include <cstdlib>

extern "C" {
extern awl::PadState padCopyStatus[4];
void HSD_PadReset();
s32 HSD_PadRumbleAdd(u8, s32, s32, u8, void*);
}

namespace {
using namespace awl;

void check(bool ok, const char* message) {
    if (!ok) {
        std::fprintf(stderr, "%s\n", message);
        std::abort();
    }
}

void* previous;
void* current;
void before(u32) { previous = VIGetCurrentFrameBuffer(); }
void after(u32) { current = VIGetCurrentFrameBuffer(); }

void display() {
    int buffers[2]{};
    VIInit();
    GXRenderModeObj mode{};
    mode.fbWidth = 640;
    mode.efbHeight = 448;
    VIConfigure(&mode);
    check(VIGetTvFormat() == VI_NTSC && vi::black(), "Unexpected initial video mode");
    VISetNextFrameBuffer(&buffers[0]);
    VIFlush();
    VISetPreRetraceCallback(before);
    VISetPostRetraceCallback(after);
    VISetNextFrameBuffer(&buffers[1]);
    VIWaitForRetrace();
    check(!previous && current == &buffers[0], "A staged frame replaced the flushed one");
    VISetBlack(FALSE);
    VIWaitForRetrace();
    check(previous == current && vi::black(), "A retrace latched unflushed changes");
    VIFlush();
    VIWaitForRetrace();
    check(previous == &buffers[0] && current == &buffers[1] && !vi::black(),
          "Pre/post callbacks did not bracket the buffer flip");
    check(VISetPreRetraceCallback(nullptr) == before && VISetPostRetraceCallback(nullptr) == after,
          "Replacing retrace callbacks lost the previous callbacks");
    const auto start = VIGetRetraceCount();
    for (int i = 0; i < 1000 && VIGetRetraceCount() == start; ++i) {}
    VIWaitForRetrace();
    check(VIGetRetraceCount() == start + 2, "Two-field scene cadence failed");
}

void controller() {
    PadSample queue[8]{};
    RumbleEntry rumble{};
    HSD_PadInit(8, queue, 1, &rumble);
    auto& config = HSD_PadLibData;
    config.repeatStart = 3;
    config.repeatInterval = 2;
    config.stickShift = 1;
    config.stickMax = 82;
    config.stickMin = 10;
    config.stickScale = 72;
    config.triggerShift = 1;
    config.triggerMin = 10;
    config.threshold = 120;
    vi::Frame frame{};
    u32 inputs = 0;
    vi::configure({
        .input = [&](u32 index) {
            check(index == inputs++, "Input was sampled more than once per game frame");
            if (index < 6) return PadInput{PadA, 1, 0, 0, -1, 130.f / 255, 131.f / 255};
            return PadInput{.stickX = 0.1f};
        },
        .frame = [&](const vi::Frame& info) { frame = info; },
    });
    VIWaitForRetrace();
    check(!inputs, "Input advanced during a loading retrace");
    HSD_PadRenewStatus();
    const u32 held = PadA | PadStickRight | PadCDown | PadAnalogR;
    const auto& pad = frame.pad;
    check(frame.number == 1 && frame.flips == 2 && pad.held == held && pad.pressed == held &&
          pad.repeat == held && padCopyStatus[0].pressed == held, "First input edge is incorrect");
    check(pad.stickX == 1 && pad.cStickY == -1 && pad.rawTriggerL == 120 &&
          pad.rawTriggerR == 121 && padCopyStatus[1].error == -1, "HAL clamping failed");
    for (int i = 1; i <= 5; ++i) {
        HSD_PadRenewStatus();
        check(!pad.pressed && pad.repeat == ((i == 3 || i == 5) ? held : 0),
              "HAL repeat cadence ignored scene settings");
    }
    HSD_PadRenewStatus();
    check(!pad.held && pad.released == held && !pad.rawStickX, "Release or stick deadzone failed");

    struct Command { u16 op : 3; u16 duration : 13; };
    Command pulse[] = {{1, 1}, {0, 0}};
    check(HSD_PadRumbleAdd(0, 1, -2, 0, pulse), "Rumble pool rejected a pulse");
    HSD_PadRenewStatus();
    check(!HSD_PadRumbleAdd(0, 2, -2, 0, pulse), "Rumble ended before its duration");
    HSD_PadRenewStatus();
    check(HSD_PadRumbleAdd(0, 3, -2, 0, pulse), "Finished rumble kept its slot");
    HSD_PadReset();
    vi::configure({});
}

} // namespace

int main() {
    display();
    controller();
}
