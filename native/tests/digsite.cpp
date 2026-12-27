#include "menu_scene.h"
#include "game/RucksackWindow.h"
#include "game/ScreenEffect.h"
#include "wlp1/DigsiteScene.h"

namespace {
using namespace menu_test;

bool black(const GXColor& color, u8 alpha) {
    return color.r == 0 && color.g == 0 && color.b == 0 && color.a == alpha;
}

void checkPage(SceneController& scenes, SaveGame& save, u32 cancel) {
    scenes.nextScene = -1;
    scenes.currentScene = 0x26;
    scenes.Load(0x26);
    scenes.Enter(0x26);
    check(scenes.current && scenes.current->id == 0x26, "The console module did not create scene 38");
    auto& scene = *static_cast<SceneConsoleDigsite*>(scenes.current);
    check(scene.menu, "The digsite scene did not create a page");
    const auto before = awl::gx::stats();
    auto& menu = *scene.menu;
    settle();
    const auto& fade = gScreenEffects->fade;
    check(black(fade.start, 255) && black(fade.target, 0) && !fade.hold,
          "The digsite did not fade from opaque black to transparent black");
    const auto after = awl::gx::stats();
    check(after.draws > before.draws && after.displayLists > before.displayLists &&
              after.unsupported == before.unsupported, "The finds or player preview failed to draw");
    check(menu.phase == Input && menu.selected->id == 0 && menu.cursor.item == 1093 &&
              menu.items[0].count == 2 && menu.items[24].item == 1090 && menu.money.target == 12345,
          "The digsite did not show the saved finds and balance");
    check(menu.pageLabel.firstNumber == 1 && !menu.left.visible && !menu.right.visible,
          "The digsite inherited the backpack page count");
    step(0, awl::PadUp);
    step(0, awl::PadLeft);
    check(menu.selected->id == 24 && menu.cursor.item == 1090, "The digsite grid did not wrap");
    step(awl::PadA);
    step(awl::PadX);
    step(awl::PadAnalogR);
    step(0, awl::PadCRight);
    check(menu.phase == Input && menu.page == 0 && menu.group == 0 && menu.selected->id == 24 &&
              menu.source == 0 && save.digFindBox.Quantity(1090) == 1 && !save.rucksack.Quantity(1090),
          "The read-only digsite page allowed a backpack action");
    step(awl::PadY);
    step();
    check(menu.preview.item == 1090 && gDialogTask->dialog.status != DialogContents::Idle,
          "The selected find did not open its help");
    settle();
    step(awl::PadB);
    settle();
    check(!menu.preview.item && menu.phase == Input, "Closing help dismissed the digsite");
    step(cancel);
    settle();
    check(black(fade.start, 0) && black(fade.target, 255) && fade.hold,
          "The digsite did not fade back to opaque black");
    scenes.Leave();
    check(!scene.menu && scenes.nextScene == -2 && gRuntimeState->field04 == 21 &&
              gRuntimeState->field08 == 32 && gRuntimeState->coordinates.x == 0,
          "The digsite did not return to the previous scene");
    scenes.Load(0);
}

void checkDigsite(SceneController& scenes, SaveGame& save) {
    scenes.lastScene = 4;
    PlayerModel player;
    const auto low = lowArenaAllocationCount;
    const auto high = highArenaAllocationCount;
    save.money.amount.value = 12345;
    check(save.digFindBox.Change(1093, 2, 0) && save.digFindBox.Change(1090, 1, 24),
          "Could not add the test finds");
    checkPage(scenes, save, awl::PadStart);
    checkPage(scenes, save, awl::PadB);
    check(lowArenaAllocationCount == low && highArenaAllocationCount == high,
          "Closing the digsite leaked menu resources");
}
} // namespace

int main(int argc, char** argv) {
    return menu_test::boot(argc, argv, "digsite", checkDigsite);
}
