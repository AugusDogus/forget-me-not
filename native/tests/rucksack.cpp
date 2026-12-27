#include "disc.h"
#include "game/Camera.h"
#include "game/EventInterpreter.h"
#include "game/FileUpdater.h"
#include "game/Frame.h"
#include "game/MapMenu.h"
#include "game/MessagePlayer.h"
#include "game/Preload.h"
#include "game/ResidentSlots.h"
#include "game/RucksackWindow.h"
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#include "game/Screen.h"
#include "game/ScreenProjection.h"
#include "game/ShadowManager.h"
#include "pad.h"
#include "sdk/aram.h"
#include "sdk/boot.h"
#include "sdk/dvd.h"
#include "sdk/gx.h"
#include "sdk/os.h"

#include <cmath>
#include <iostream>
#include <stdexcept>

void InitializeGame();
extern "C" {
void LoadCommonFaceAnimations();
void LoadChapterCharacterModel(s32);
void LoadMotionSlot(s32, u8);
s32 GetChapterMotionBank(s32);
void ReleaseChapterCharacterModel(s32);
void ReleaseMotionSlot(s32);
void ReleaseSharedFaceAnimations();
s32 GetRucksackStaminaMotion(RucksackMenu*);
extern ConversationWindow* gDialogTask;
extern awl::PadState padCopyStatus[4];
extern u32 lowArenaAllocationCount, highArenaAllocationCount;
}

namespace {
void check(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

void step(u32 pressed = 0, u32 repeat = 0) {
    padCopyStatus[0].pressed = pressed;
    padCopyStatus[0].repeat = repeat;
    gTasks->BeginUpdate(0);
    gTasks->UpdateQueue::Update(0);
    gTasks->UpdateQueue::Clear();
    gScreen->BeginFrame();
    gTasks->DrawQueue::Draw(0);
    gTasks->DrawQueue::Clear();
    awl::os::waitForRetrace();
    AdvanceFrame();
}

void settle() {
    for (int i = 0; i < 25; ++i) step();
}

void checkCursor(RucksackMenu& menu, int index) {
    settle();
    const auto& slot = menu.items[index];
    check(menu.selected->id == index && std::abs(menu.cursor.position.x - slot.position.x) < 0.1f &&
              std::abs(menu.cursor.position.y - slot.position.y - 8) < 0.1f,
          "Cursor did not reach the selected slot");
    check(menu.cursor.item == slot.item && menu.cursor.enabled == (slot.item != 0),
          "Item label did not follow the cursor");
}

void checkControls(RucksackMenu& menu, SaveGame& save) {
    const auto before = awl::gx::stats();
    settle();
    const auto after = awl::gx::stats();
    check(after.draws > before.draws && after.displayLists > before.displayLists &&
              after.unsupported == before.unsupported,
          "Backpack or player preview failed to draw");
    check(menu.phase == Input && menu.items[0].item == 1075 && menu.items[0].count == 3,
          "Backpack did not finish opening on the first item");
    const auto stamina = save.player.stamina.value;
    save.player.stamina.value = 20000;
    check(GetRucksackStaminaMotion(&menu) == 20, "The preview ignored critical stamina");
    save.player.stamina.value = 40000;
    check(GetRucksackStaminaMotion(&menu) == 22, "The preview ignored low stamina");
    save.player.stamina.value = stamina;
    check(menu.pageLabel.firstNumber == 14 && menu.pageLabel.secondNumber == 1 &&
              menu.money.target == 12345,
          "Backpack showed the wrong page count or account balance");
    checkCursor(menu, 0);
    step(0, awl::PadRight);
    checkCursor(menu, 1);
    step(0, awl::PadStickLeft);
    step(0, awl::PadLeft);
    checkCursor(menu, 4);
    step(0, awl::PadLeft);
    step(awl::PadA);
    step(0, awl::PadDown);
    step(0, awl::PadDown);
    step(0, awl::PadLeft);
    step(awl::PadA);
    check(menu.items[3].item == 1077 && menu.items[12].item == 1076 &&
              menu.items[12].count == 4 && save.rucksack.FindPosition(1077, 0) == 3,
          "Exchanging occupied slots lost the stack order");
    step(0, awl::PadUp);
    step(0, awl::PadUp);
    step(0, awl::PadLeft);
    step(0, awl::PadLeft);
    step(awl::PadA);
    check(menu.source == 2 && menu.items[0].showOverlay, "Selecting a stack did not mark its slot");
    step(0, awl::PadCRight);
    check(menu.group == 0 && menu.source == 2, "Changing categories moved a marked stack");
    step(awl::PadB);
    check(menu.phase == Input && menu.source == 0 && !menu.items[0].showOverlay,
          "Cancel did not drop the current selection");
    step(awl::PadA);
    step(0, awl::PadRight);
    step(awl::PadA);
    check(menu.items[0].item == 0 && menu.items[1].item == 1075 &&
              save.rucksack.FindPosition(1075, 0) == 1,
          "Stack did not move to the empty slot");
    step(awl::PadA);
    step(awl::PadA);
    check(menu.selected->id == RucksackButton::Hand && menu.equipped.item == 1075 &&
              save.player.item == 1075 && save.rucksack.Quantity(1075) == 2,
          "Confirming the same slot did not equip one item");
    step(awl::PadA);
    step(awl::PadA);
    check(menu.equipped.item == 0 && save.player.item == 0 && save.rucksack.Quantity(1075) == 3,
          "Returning the equipped item lost its stack count");
    step(0, awl::PadDown);
    step(awl::PadAnalogR);
    check(menu.page == 1 && menu.left.visible && menu.items[1].item == 0 &&
              menu.pageLabel.secondNumber == 2,
          "Right trigger did not advance to an empty page");
    step(awl::PadAnalogL);
    check(menu.page == 0 && !menu.left.visible && menu.items[1].item == 1075,
          "Left trigger did not restore the first page");
    step(0, awl::PadCRight);
    check(menu.group == 1 && menu.tabs[1].selected, "C-stick did not select the next category");
    step(0, awl::PadCLeft);
    check(menu.group == 0 && menu.tabs[0].selected, "C-stick did not restore the first category");
    step(0, awl::PadUp);
    step(0, awl::PadUp);
    check(menu.selected->id == 25 && menu.cursor.enabled, "Cursor did not reach the active tab");
    step(0, awl::PadLeft);
    check(menu.selected->id == 31, "Cursor did not wrap over the unused tab edges");
    step(0, awl::PadRight);
    step(0, awl::PadDown);
    step(0, awl::PadDown);
    step(0, awl::PadRight);
    checkCursor(menu, 1);
    step(awl::PadY);
    step();
    check(menu.preview.item == 1075 && gDialogTask->dialog.status != DialogContents::Idle,
          "Item help did not open with the selected item");
    settle();
    step(awl::PadB);
    settle();
    check(menu.preview.item == 0 && gDialogTask->dialog.status == DialogContents::Idle &&
              menu.phase == Input,
          "Closing help left an active preview or dismissed the backpack");
}

void checkMap(MapMenu& map) {
    settle();
    check(map.state == Input && map.count == 14, "Chapter one map did not open with 14 locations");
    const auto initial = map.cursor.position.x;
    padCopyStatus[0].rawStickX = 72;
    step();
    padCopyStatus[0].rawStickX = 0;
    settle();
    check(map.cursor.position.x > initial, "Map ignored horizontal movement");
    step(awl::PadAnalogR);
    settle();
    check(map.hovering && map.cursor.enabled, "Map did not snap to a labeled marker");
    const auto marker = map.selected;
    step(awl::PadAnalogR);
    settle();
    check(map.selected == (marker + 1) % map.count, "Map did not cycle to the next marker");
    step(awl::PadA);
    step();
    check(gDialogTask->dialog.status != DialogContents::Idle, "Map description did not open");
    settle();
    step(awl::PadB);
    settle();
    check(gDialogTask->dialog.status == DialogContents::Idle && map.state == Input,
          "Closing a map description dismissed the map");
}

void checkBackpack(SaveGame& save) {
    save.rooms[0] = 3;
    save.money.amount.value = 12345;
    auto& bag = save.rucksack;
    check(bag.ChangeAt(1075, 3, -1, 0, 0) && bag.ChangeAt(1076, 4, -1, 0, 3) &&
              bag.ChangeAt(1077, 1, -1, 0, 12), "Could not fill the rucksack");
    RucksackScene scene(17, 0);
    check(scene.first && !scene.second, "Scene did not start in the backpack");
    checkControls(*scene.first, save);
    step(awl::PadX);
    settle();
    scene.Leave();
    check(!scene.first && scene.second, "X did not switch to the map");
    checkMap(*scene.second);
    step(awl::PadB);
    settle();
    scene.Leave();
    check(scene.first && !scene.second, "B did not return to the backpack");
    settle();
    step(0, awl::PadRight);
    step(awl::PadStart);
    settle();
    scene.Leave();
    check(!scene.first && !scene.second && gSceneController->nextScene == -2 &&
              gRuntimeState->coordinates.x == 1,
          "Start did not save the cursor and request the previous scene");
}

void checkDirectMap(SceneController& scenes) {
    scenes.nextScene = -1;
    scenes.currentScene = 18;
    scenes.Enter(18);
    RucksackScene scene(18, 2);
    settle();
    check(!scene.first && scene.second && scene.second->state == Input,
          "Direct map request opened the backpack");
    step(awl::PadB);
    settle();
    scene.Leave();
    check(!scene.first && !scene.second && scenes.nextScene == -2,
          "Direct map cancellation did not request the previous scene");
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
    gTasks->Register(&projection, 0xe000);
    SaveGame save;
    RuntimeState runtime;
    SceneController scenes;
    scenes.currentScene = 17;
    scenes.lastScene = 4;
    scenes.Enter(17);
    AwlCreateEraseManager("rucksack", 1);
    EventManager events;
    ShadowManager shadows;
    Camera camera;
    AwlCreateIconManager("rucksack", 2);
    ResidentSlots residents;
    LoadCommonFaceAnimations();
    LoadChapterCharacterModel(0);
    LoadMotionSlot(GetChapterMotionBank(0), 0);
    const auto low = lowArenaAllocationCount;
    const auto high = highArenaAllocationCount;
    checkBackpack(save);
    checkDirectMap(scenes);
    check(lowArenaAllocationCount == low && highArenaAllocationCount == high,
          "Closing the backpack leaked menu resources");
    ReleaseMotionSlot(GetChapterMotionBank(0));
    ReleaseChapterCharacterModel(0);
    ReleaseSharedFaceAnimations();
    AwlDestroyIconManager();
} catch (const std::exception& error) {
    std::cerr << "Backpack test failed. " << error.what() << '\n';
    return 1;
}
