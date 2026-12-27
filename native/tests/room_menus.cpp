#include "menu_scene.h"
#include "game/CookingData.h"

namespace {
using namespace menu_test;

void checkAlarm(SceneController& scenes, SaveGame& save) {
    auto& alarm = save.calendar;
    const auto show = [&] {
        openRoomMenu(scenes, 34);
        check(gDialogTask->dialog.status != DialogContents::Idle,
              "The clock instructions did not open");
        step(awl::PadB);
        settle();
        check(gDialogTask->dialog.status == DialogContents::Idle,
              "Could not dismiss the clock instructions");
    };
    show();
    step(awl::PadAnalogR);
    step(awl::PadA);
    step(0, awl::PadA);
    step(awl::PadStart);
    settle();
    closeRoomMenu(scenes);
    check(alarm.hour == 11 && alarm.minute == 36 && alarm.second &&
              gRuntimeState->field390 == 58 && gRuntimeState->coordinates.x == 58,
          "The alarm did not wrap around midnight or save the setting");
    gClock->Set(1, 0, 0, 0, 17, 30, 0);
    gRuntimeState->field390 = 0;
    show();
    padCopyStatus[0].rawTriggerR = 144;
    step(0, awl::PadAnalogR);
    padCopyStatus[0].rawTriggerR = 145;
    step(0, awl::PadAnalogR);
    padCopyStatus[0].rawTriggerR = 0;
    step(awl::PadB);
    settle();
    closeRoomMenu(scenes);
    check(alarm.hour == 11 && alarm.minute == 36 && !alarm.second &&
              gRuntimeState->field04 == 17 && gRuntimeState->field08 == 32,
          "The alarm did not recover its time or turn off");
    show();
    step(awl::PadA);
    step(awl::PadB);
    settle();
    closeRoomMenu(scenes);
    check(!alarm.second && alarm.hour == 11 && alarm.minute == 24,
          "The disabled clock forgot its last position");
}

void checkFridge(SceneController& scenes, SaveGame& save) {
    auto& bag = save.rucksack;
    auto& fridge = save.refrigerator;
    check(bag.ChangeAt(43, 3, -1, 1, 0), "Could not put produce in the rucksack");
    openRoomMenu(scenes, 36);
    step(awl::PadA);
    step(awl::PadA);
    step(0, awl::PadDown);
    step(awl::PadA);
    check(bag.Quantity(43) == 1 && fridge.Quantity(43) == 2,
          "The refrigerator did not store two crops");
    step(awl::PadA);
    step(awl::PadA);
    step(awl::PadA);
    check(bag.Quantity(43) == 3 && !fridge.Quantity(43),
          "The refrigerator did not return both crops");
    step(awl::PadB);
    settle();
    closeRoomMenu(scenes);
}

void checkCooking(SceneController& scenes, SaveGame& save) {
    openRoomMenu(scenes, 37);
    // Dismiss each prompt, choose Salad and select one crop.
    for (int i = 0; i < 2; ++i) {
        check(gDialogTask->dialog.status != DialogContents::Idle, "Cooking instructions did not open");
        step(awl::PadA);
        settle();
        step(awl::PadA);
        settle();
    }
    check(save.rucksack.Quantity(43) == 2, "Salad did not reserve one crop");
    step(awl::PadStart);
    answer(true);
    check(scenes.cooking && scenes.cooking->success && scenes.cooking->Result() == 1156 &&
              save.player.cookingSkill.points == 44,
          "Making a salad did not award the dish and experience");
    closeRoomMenu(scenes);
}

void roomMenus(SceneController& scenes, SaveGame& save) {
    save.rooms[0] = 3;
    gClock->Set(1, 0, 0, 0, 6, 0, 0);
    const auto low = lowArenaAllocationCount, high = highArenaAllocationCount;
    checkAlarm(scenes, save);
    checkFridge(scenes, save);
    checkCooking(scenes, save);
    check(lowArenaAllocationCount == low && highArenaAllocationCount == high,
          "Closing a room menu leaked resources");
}
} // namespace

int main(int argc, char** argv) {
    return menu_test::boot(argc, argv, "room_menus", roomMenus);
}
