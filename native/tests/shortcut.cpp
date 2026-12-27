#include "disc.h"
#include "game/FileUpdater.h"
#include "game/Frame.h"
#include "game/FrameEvents.h"
#include "game/Light.h"
#include "game/Preload.h"
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#include "game/Screen.h"
#include "game/ScreenProjection.h"
#include "game/Shortcut.h"
#include "pad.h"
#include "sdk/aram.h"
#include "sdk/dvd.h"
#include "sdk/gx.h"
#include "sdk/os.h"
#include "sdk/world.h"

#include <iostream>
#include <stdexcept>

void InitializeGame();
extern "C" {
extern u32 lowArenaAllocationCount, highArenaAllocationCount;
extern awl::PadState padCopyStatus[4];
bool TryOpenShortcutMenu(Shortcut*);
bool IsShortcutMenuClosed(Shortcut*);
void CloseShortcutMenu(Shortcut*);
}

namespace {
void check(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}

void drawFrame(Shortcut& menu, u32 repeat, u32 draws, u32 lists) {
    padCopyStatus[0].repeat = repeat;
    const auto before = awl::gx::stats();
    menu.BeginUpdate(0);
    gScreen->BeginFrame();
    gTasks->DrawQueue::Draw(0);
    gTasks->DrawQueue::Clear();
    const auto after = awl::gx::stats();
    check(after.draws == before.draws + draws && after.displayLists == before.displayLists + lists &&
              after.unsupported == before.unsupported, "Shortcut graphics or model submissions changed");
    AdvanceFrame();
}

void checkSelection(const Shortcut& menu, s32 item, s32 count, s32 previous, s32 next) {
    const auto& current = menu.items[0];
    check(menu.selected == item && current.item == item && current.count == count &&
              menu.items[1].item == previous && menu.items[2].item == next,
          "Shortcut picked the wrong item, quantity or neighbors");
    check(current.model && current.model->id == item && current.model->HasItem() &&
              current.model->position.x == menu.currentAnchor.x &&
              current.model->position.y == menu.currentAnchor.y + menu.offset.y &&
              current.model->depth == 700 && current.model->radius == 48 * current.scale,
          "Shortcut model does not match the selected item or its layout");
}

void checkShortcut() {
    SaveGame save;
    RuntimeState runtime;
    const auto low = lowArenaAllocationCount, high = highArenaAllocationCount;
    auto* menu = static_cast<Shortcut*>(AwlCreateShortcutMenu());
    check(IsShortcutMenuClosed(menu) && TryOpenShortcutMenu(menu) && !TryOpenShortcutMenu(menu) &&
              menu->offset.y == -480, "Shortcut failed to open exactly once");
    drawFrame(*menu, 0, 60, 0);
    check(!menu->selected && menu->offset.y == -336, "Empty shortcut did not start sliding in");
    for (int i = 0; i < 26; ++i) drawFrame(*menu, 0, 60, 0);
    check(menu->offset.y == 0 && menu->empty.position.y == menu->nameAnchor.y,
          "Empty shortcut did not settle on its layout anchor");
    CloseShortcutMenu(menu);
    check(IsShortcutMenuClosed(menu), "Shortcut did not close");
    drawFrame(*menu, 0, 0, 0);

    auto& bag = save.rucksack;
    check(bag.ChangeAt(1075, 3, -1, 0, 0) && bag.ChangeAt(1076, 4, -1, 0, 3) &&
              bag.ChangeAt(1077, 1, -1, 0, 12), "Could not fill the rucksack");
    check(TryOpenShortcutMenu(menu), "Shortcut failed to reopen");
    drawFrame(*menu, 0, 141, 12);
    check(ambientLight.r == 130 && ambientLight.g == 100 && ambientLight.b == 50 &&
              ambientLight.a == 0,
          "Shortcut item preview did not apply the menu ambient color");
    checkSelection(*menu, 1075, 3, 1077, 1076);
    drawFrame(*menu, awl::PadStickRight, 159, 12);
    checkSelection(*menu, 1076, 4, 1075, 1077);
    check(menu->cursor[0] == 3 && menu->next.steady && !menu->previous.steady,
          "Right navigation did not skip empty slots or highlight the arrow");
    drawFrame(*menu, awl::PadStickLeft, 141, 12);
    drawFrame(*menu, awl::PadStickLeft, 123, 12);
    checkSelection(*menu, 1077, 1, 1076, 1075);
    check(menu->cursor[0] == 12 && menu->previous.steady && !menu->next.steady,
          "Left navigation did not wrap or highlight the arrow");
    drawFrame(*menu, awl::PadCLeft, 78, 0);
    check(menu->page == 6 && !menu->selected && !menu->items[0].model &&
              !menu->items[1].model && !menu->items[2].model,
          "Empty page retained an item model");
    drawFrame(*menu, awl::PadCRight, 123, 12);
    checkSelection(*menu, 1077, 1, 1076, 1075);
    drawFrame(*menu, awl::PadCRight, 150, 12);
    CloseShortcutMenu(menu);
    delete menu;
    check(runtime.field39C == 1 && runtime.values[0] == 12, "Shortcut did not save cursor positions");

    menu = static_cast<Shortcut*>(AwlCreateShortcutMenu());
    check(menu->page == 1 && TryOpenShortcutMenu(menu), "Shortcut did not restore the page");
    drawFrame(*menu, 0, 150, 12);
    checkSelection(*menu, 1075, 3, 1077, 1076);
    drawFrame(*menu, awl::PadCLeft, 123, 12);
    checkSelection(*menu, 1077, 1, 1076, 1075);
    CloseShortcutMenu(menu);
    delete menu;
    check(lowArenaAllocationCount == low && highArenaAllocationCount == high,
          "Shortcut leaked allocations");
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
    checkShortcut();
} catch (const std::exception& error) {
    std::cerr << "Shortcut test failed. " << error.what() << '\n';
    return 1;
}
