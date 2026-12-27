#include "menu_scene.h"

namespace {
using namespace menu_test;

void dismiss() {
    check(gDialogTask->dialog.status != DialogContents::Idle, "Seed maker message did not open");
    step(awl::PadA);
    settle();
}

void changePage(SceneController& scenes, int source, int destination) {
    scenes.Leave();
    check(scenes.nextScene == -1 && gRuntimeState->field04 == source && gRuntimeState->field08 == destination,
          "The seed maker switched to the wrong page");
    settle();
}

void openPicker(SceneController& scenes, int page) {
    step(awl::PadA);
    answer(true);
    changePage(scenes, 8, page);
    dismiss();
}

void cancelPicker(SceneController& scenes, int page) {
    step(awl::PadB);
    settle();
    changePage(scenes, page, 8);
}

void wrapToLastSlot() {
    step(0, awl::PadUp);
    step(0, awl::PadLeft);
}

void checkShelf(SceneController& scenes, SaveGame& save) {
    gClock->Set(1, 0, 0, 0, 6, 0, 0);
    PlayerModel player;
    const auto low = lowArenaAllocationCount, high = highArenaAllocationCount;
    auto& maker = save.seedMaker;
    auto& bag = save.rucksack;
    openRoomMenu(scenes, 25);
    step(awl::PadY);
    settle();
    check(gDialogTask->dialog.kind == 2 && gDialogTask->dialog.status != DialogContents::Idle,
          "Seed maker help did not open");
    step(awl::PadB);
    settle();
    check(gDialogTask->dialog.kind == 0, "Seed maker help left the alternate window open");
    step(awl::PadA);
    settle();
    dismiss();
    check(maker.Empty(0), "The empty rucksack started the seed maker");

    // Move up and left from the first cell to wrap to the last slot.
    check(bag.ChangeAt(31, 2, -1, 3, 0), "Could not add two tomatoes to the rucksack");
    wrapToLastSlot();
    step(awl::PadA);
    answer(false);
    check(maker.Empty(11) && bag.Quantity(31) == 2, "Declining the seed maker consumed a tomato");
    openPicker(scenes, 9);
    cancelPicker(scenes, 9);
    check(maker.Empty(11) && bag.Quantity(31) == 2, "Canceling crop selection consumed a tomato");
    // Returning without a crop resets the shelf cursor to the first slot.
    wrapToLastSlot();
    openPicker(scenes, 9);
    check(gRuntimeState->field28 == 11, "The seed maker did not retain the selected slot");
    step(awl::PadA);
    answer(true);
    changePage(scenes, 9, 8);
    check(bag.Quantity(31) == 1 && GetSeedMakerItem(&maker, 11) == 31 &&
              GetSeedMakerProgressStage(&maker, 11) == 1, "The seed maker did not start one tomato");
    dismiss();
    step(awl::PadA);
    settle();
    dismiss();
    step(awl::PadB);
    settle();
    closeRoomMenu(scenes);
    check(gRuntimeState->field04 == 8 && gRuntimeState->field08 == 32,
          "Closing the seed maker did not return to the room");
    check(GetSeedMakerTimeRemaining(&maker, 11) == 36, "A tomato should take 36 hours");
    for (int hour = 1; hour < 36; ++hour)
        check(!AdvanceSeedMaker(&maker), "The seed maker finished early");
    check(AdvanceSeedMaker(&maker) && maker.Ready(11) && GetSeedMakerItem(&maker, 11) == FirstSeed &&
              maker.slots[11].quantity == 2, "One tomato did not produce two seeds");
    openRoomMenu(scenes, 25);
    wrapToLastSlot();
    openPicker(scenes, 10);
    step(awl::PadA);
    settle();
    step(0, awl::PadDown);
    step(awl::PadB);
    settle();
    cancelPicker(scenes, 10);
    check(!bag.Quantity(FirstSeed) && maker.slots[11].quantity == 2,
          "Canceling the quantity picker transferred seeds");
    for (int quantity : {1, 2}) {
        openPicker(scenes, 10);
        check(gRuntimeState->field2C == 11 && gRuntimeState->field38 == FirstSeed &&
                  gRuntimeState->field30 == 3 - quantity, "The wrong seeds reached the rucksack menu");
        step(awl::PadA);
        settle();
        if (quantity == 1) step(0, awl::PadDown);
        step(awl::PadA);
        settle();
        dismiss();
        changePage(scenes, 10, 8);
        check(bag.Quantity(FirstSeed) == quantity && maker.slots[11].quantity == 2 - quantity &&
                  maker.Empty(11) == (quantity == 2), "Collecting seeds lost or duplicated the remainder");
    }
    step(awl::PadStart);
    settle();
    closeRoomMenu(scenes);
    check(low == lowArenaAllocationCount && high == highArenaAllocationCount,
          "Closing the seed maker leaked menu resources");
}
} // namespace

int main(int argc, char** argv) {
    return menu_test::boot(argc, argv, "seed_maker", checkShelf);
}
