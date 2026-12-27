#include "disc.h"
#include "game/FileUpdater.h"
#include "game/Frame.h"
#include "game/FrameEvents.h"
#include "game/MessagePlayer.h"
#include "game/Preload.h"
#include "game/SaveGame.h"
#include "game/Screen.h"
#include "game/ScreenProjection.h"
#include "game/SlotDisplay.h"
#include "hints.h"
#include "sdk/aram.h"
#include "sdk/dvd.h"
#include "sdk/gx.h"
#include "sdk/os.h"

#include <cstring>
#include <iostream>
#include <stdexcept>

void InitializeGame();
extern "C" {
extern u32 lowArenaAllocationCount, highArenaAllocationCount;
Agc* GetOperationGuideGraphics();
s32 UpdateCommandSlotDisplay(SlotDisplay::Screen*);
u32 ResolveActorMessageIndex(const MessageFormatter*, u32);
}

namespace {
void check(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}

void checkDigits(const MenuTextLabel& label, unsigned value) {
    const u8 expected[]{0x80, u8(value / 10), 0x80, u8(value % 10), 0};
    check(label.text.data && !std::memcmp(label.text.data, expected, sizeof(expected)),
          "Clock label contains the wrong two encoded digits");
}

void drawFrame(SlotDisplay::Screen& overlay, u32 hour, u32 minute, u32 draws) {
    gClock->Set(0, 0, 0, 0, hour, minute, 0);
    const auto before = awl::gx::stats();
    UpdateCommandSlotDisplay(&overlay);
    const auto& clock = overlay.clock;
    check(clock.task.priority == 0xc903 && clock.morning == (hour < 12) && clock.periodLabel.text.data &&
              !std::memcmp(clock.periodLabel.text.data, clock.morning ? clock.am : clock.pm, 5),
          "Clock did not queue the correct AM or PM label");
    checkDigits(clock.hourLabel, hour % 12);
    checkDigits(clock.minuteLabel, minute);
    gScreen->BeginFrame();
    gTasks->DrawQueue::Draw(0);
    gTasks->DrawQueue::Clear();
    const auto after = awl::gx::stats();
    check(after.draws == before.draws + draws && after.unsupported == before.unsupported,
          "Operation guide submitted the wrong number of quads or an unsupported GX command");
    AdvanceFrame();
}

void checkOverlay() {
    SlotDisplay::Screen overlay;
    auto* atlas = GetOperationGuideGraphics();
    check(atlas && overlay.resource == atlas && atlas->header && atlas->textures &&
              atlas->header->rootCount == 5 && atlas->RootAt(1)->groupCount == 38,
          "Missing operation guide graphics or command icons");
    const auto& clock = overlay.clock;
    check(clock.periodLabel.position.x == 166 && clock.periodLabel.position.y == -122 &&
              clock.hourLabel.position.x == 206 && clock.minuteLabel.position.x == 246 &&
              clock.hourLabel.position.y == -126 && clock.minuteLabel.position.y == -126 &&
              clock.periodLabel.depth == 0.4f && clock.hourLabel.depth == 0.4f &&
              clock.minuteLabel.depth == 0.4f, "Incorrect clock layout");
    for (int slot = 0; slot < 4; ++slot) {
        const auto& button = overlay.buttons[slot];
        auto* frame = atlas->FrameAt(0, slot, 0);
        check(!overlay.slots[slot] && button.icon == atlas && button.position.x == frame->x &&
                  button.position.y == frame->y && button.depth == 0.5f, "Incorrect guide button layout");
    }
    drawFrame(overlay, 6, 5, 59);

    // The held-child action has four buttons and a separate selection icon.
    constexpr int actions[]{3, 29, 33, 31};
    constexpr int groups[]{14, 4, 25, 23};
    for (int i = 0; i < 4; ++i) overlay.slots[i] = actions[i];
    overlay.selection = 10;
    overlay.showSelection = true;
    overlay.Refresh();
    for (int i = 0; i < 4; ++i) {
        const auto& icon = overlay.icons[i];
        check(icon.group.entry == atlas->GroupAt(1, groups[i]) && icon.repeat == (i == 0) &&
                  icon.position.x == overlay.buttons[i].position.x &&
                  icon.position.y == overlay.buttons[i].position.y,
              "Command icon does not match its button");
    }
    check(overlay.selectionIcon.group.entry == atlas->GroupAt(1, 26), "Incorrect selection icon");
    drawFrame(overlay, 17, 42, 71);
    // Live hints move the action art off the keys without changing the
    // original slot selection, game resources or animated draw counts.
    awl::hints::update({}, nullptr);
    overlay.slots[0] = 4;
    overlay.Refresh();
    check(overlay.previous[0] == 4 && overlay.icons[0].fadeCounter == 14,
          "Changing to an action with the same icon restarted the fade");
    for (int i = 1; i < 15; ++i) drawFrame(overlay, 17, 42, 71);
    drawFrame(overlay, 17, 43, 67);
    // The clock separator is painted three pixels right of the border's origin.
    const float separator = atlas->FrameAt(4, 0, 0)->x + overlay.border.group.position.x +
                            3 * overlay.border.scale.x;
    check(clock.periodLabel.position.x + 40 == clock.hourLabel.position.x &&
              clock.hourLabel.position.x + 40 == clock.minuteLabel.position.x &&
              separator > clock.hourLabel.position.x + 31 && separator < clock.minuteLabel.position.x - 5,
          "The desktop clock covers the separator in the guide artwork");
    check(overlay.icons[3].group.position.x - overlay.icons[0].group.position.x >= 64,
          "The pulsing Look action can overlap the Eat action");
    for (int i = 0; i < 4; ++i) {
        auto* frame = atlas->FrameAt(0, i, 0);
        const auto& button = overlay.buttons[i].group.position;
        const auto& action = overlay.icons[i].group.position;
        check(button.x + frame->x == action.x && button.y + frame->y - action.y >= 30,
              "Action and keycap are misaligned or overlap");
        check(overlay.icons[i].group.entry == atlas->GroupAt(1, groups[i]),
              "Desktop controls changed a command icon");
    }
    check(overlay.icons[0].active && overlay.icons[0].scaleCounter == 15 &&
              !overlay.icons[1].active && overlay.icons[1].scale.x == 1.2f,
          "Only the first command icon should repeat its animation");
    overlay.slots[0] = 104;
    overlay.Refresh();
    check(overlay.icons[0].group.entry == atlas->GroupAt(1, 37) && overlay.icons[0].fadeCounter == 15,
          "Switching icon groups did not start the final command animation");
    overlay.showSelection = false;
    for (auto& action : overlay.slots) action = 0;
    overlay.Refresh();
    drawFrame(overlay, 23, 59, 59);
}

void checkPhraseIndex() {
    SaveGame save;
    MessageFormatter format;
    format.field64 = 3;
    check(ResolveActorMessageIndex(&format, 2) == 3 * 7 + 2, "Incorrect resident phrase index");
    save.spouse = 3;
    check(ResolveActorMessageIndex(&format, 2) == 43 * 7 + 2, "Incorrect spouse phrase index");
}
} // namespace

int main(int argc, char** argv) try {
    check(argc == 2, "Expected a path to the GYWEE9 revision 0 ISO");
    const awl::Disc disc(argv[1]);
    awl::dvd::mount(disc);
    ARInit(nullptr, 0);
    ARQInit();
    InitializeGame();
    FileUpdater updater;
    PreloadManager preloads;
    SelectFileUpdate(gFileUpdater, 0);
    updater.Start();
    for (int i = 0; i < 10000 && !IsFileUpdateDone(&updater); ++i) {
        gTasks->BeginUpdate(0);
        gTasks->DrawQueue::Clear();
        awl::os::waitForRetrace();
        AdvanceFrame();
    }
    check(IsFileUpdateDone(&updater), "Common files did not finish loading");
    updater.Finish();
    ScreenProjection projection;
    const auto low = lowArenaAllocationCount, high = highArenaAllocationCount;
    checkOverlay();
    check(lowArenaAllocationCount == low && highArenaAllocationCount == high,
          "Operation guide leaked allocations");
    checkPhraseIndex();
} catch (const std::exception& error) {
    std::cerr << "Operation guide test failed. " << error.what() << '\n';
    return 1;
}
