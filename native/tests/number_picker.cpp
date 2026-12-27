#include "disc.h"
#include "game/FileUpdater.h"
#include "game/Frame.h"
#include "game/NumberPicker.h"
#include "game/Preload.h"
#include "game/Screen.h"
#include "game/ScreenProjection.h"
#include "pad.h"
#include "sdk/aram.h"
#include "sdk/dvd.h"
#include "sdk/gx.h"
#include "sdk/os.h"

#include <cstring>
#include <iostream>
#include <stdexcept>

void InitializeGame();
extern "C" {
extern Agc* activeMenu;
void QueueMenuBlending(TaskManager*);
void QueueMenuAgcPass(TaskManager*);
extern u32 lowArenaAllocationCount, highArenaAllocationCount;
u32 GetNumberPickerValue(const NumberPicker*);
void EnableNumberPickerCentering(NumberPicker*);
}

namespace {
void check(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

auto draw(NumberPicker& picker) {
    const auto before = awl::gx::stats();
    QueueMenuBlending(gTasks);
    QueueMenuAgcPass(gTasks);
    picker.Register(gTasks);
    check(picker.MarkerPass()->priority == 0xc013 && picker.TextPass()->priority == 0xc903,
          "Number picker did not queue its arrows and caption");
    gScreen->BeginFrame();
    gTasks->DrawQueue::Draw(0);
    gTasks->DrawQueue::Clear();
    const auto after = awl::gx::stats();
    check(after.unsupported == before.unsupported, "Number picker used an unsupported GX command");
    AdvanceFrame();
    return after.draws - before.draws;
}

void checkPicker() {
    NumberPicker picker;
    check(!picker.enabled && picker.Update(awl::PadLeft, awl::PadA) == 0, "Inactive picker handled input");
    check(picker.up.item.icon == activeMenu && picker.down.item.icon == activeMenu &&
          picker.up.frames == 30 && picker.down.frames == 30, "Picker arrows did not initialize");
    check(draw(picker) == 0, "Inactive picker drew a caption or arrows");
    picker.SetRange(18, 1, 99);
    check(picker.minimum == 1 && picker.maximum == 18 && picker.current == 18,
          "Picker did not normalize the bounds and clamp the starting quantity");
    const Point position = {12, 24};
    picker.SetPosition(&position);
    picker.SetDepth(300);
    check(picker.label.position.x == -4 && picker.label.position.y == 24 &&
          picker.up.position.x == 28 && picker.up.position.y == 20 && picker.down.position.y == 60,
          "Picker did not align the arrows with its left-aligned caption");
    picker.enabled = 1;
    check(picker.Update(0, 0) == 1, "Active picker did not wait for input");
    const u8 eighteen[] = {0x80, 0xef, 0x80, 1, 0x80, 8, 0};
    check(picker.label.text.data && !std::memcmp(picker.label.text.data, eighteen, sizeof(eighteen)),
          "Quantity caption did not format 18");
    const auto bare = draw(picker);
    const auto& key = menuIconKeys[25];
    SetNumberPickerIcon(&picker, activeMenu, key.root, key.group, key.animated);
    EnableNumberPickerCentering(&picker);
    picker.Refresh();
    check(picker.label.position.x == -20 && picker.label.position.y == 8 &&
          picker.up.position.x == 12 && picker.up.position.y == 4 && picker.down.position.y == 44 &&
          picker.icon.position.x == 12 && picker.icon.position.y == 24 && picker.icon.depth == 300,
          "Centered picker did not place its backing icon, caption and arrows together");
    const auto upper = draw(picker);
    check(bare > 0 && upper > bare, "Picker did not draw the quantity and its backing icon");
    check(picker.Update(awl::PadDown, 0) == 2 && picker.current == 17, "Down did not decrement");
    check(draw(picker) == upper + 1, "Up arrow did not reappear below the upper limit");
    check(picker.Update(awl::PadStickRight, 0) == 2 && picker.current == 7, "Right did not subtract ten");
    const auto interior = draw(picker);
    check(picker.Update(awl::PadRight, 0) == 2 && picker.current == 1, "Quantity fell below one");
    check(draw(picker) + 1 == interior, "Down arrow did not disappear at the lower limit");
    check(picker.Update(awl::PadUp, 0) == 2 && picker.current == 2, "Up did not increment");
    check(picker.Update(awl::PadLeft, 0) == 2 && picker.current == 12, "Left did not add ten");
    check(picker.Update(awl::PadStickLeft, 0) == 2 && picker.current == 18, "Quantity exceeded the limit");
    check(picker.Update(awl::PadDown, awl::PadA) == 3 && !picker.enabled && GetNumberPickerValue(&picker) == 18,
          "A did not confirm the selected quantity");
    check(draw(picker) == 0, "Confirmed picker stayed visible");
    picker.SetRange(1, 5, 0);
    picker.enabled = 1;
    check(picker.Update(0, awl::PadB) == 4 && !picker.enabled && picker.current == 1,
          "B did not cancel the new quantity selection");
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
    checkPicker();
    check(lowArenaAllocationCount == low && highArenaAllocationCount == high,
          "Number picker retained allocations");
} catch (const std::exception& error) {
    std::cerr << "Number picker test failed. " << error.what() << '\n';
    return 1;
}
