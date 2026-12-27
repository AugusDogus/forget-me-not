#include "menu_scene.h"

namespace {
using namespace menu_test;

enum class Selection { Cross, Inspect };

void run(SceneController& scenes, Rucksack& bag, Selection mode, bool cancel) {
    const bool inspect = mode == Selection::Inspect;
    gRuntimeState->field48 = inspect;
    const auto low = lowArenaAllocationCount, high = highArenaAllocationCount;
    const auto first = bag.Quantity(31), second = bag.Quantity(43);
    const auto before = awl::gx::stats();
    openRoomMenu(scenes, 35);
    check(awl::gx::stats().displayLists > before.displayLists, "Tartan preview did not draw");

    step(awl::PadStart);
    step(awl::PadX);
    step(awl::PadZ);
    step(awl::PadAnalogR);
    step(awl::PadA);
    check(bag.Quantity(31) == first, "An empty slot consumed the first item");
    step(awl::PadAnalogL);
    // The top and bottom rows wrap past the hidden hand and category buttons.
    step(0, awl::PadUp);
    step(awl::PadA);
    check(bag.Quantity(31) == first, "Moving up stayed on the first crop");
    step(0, awl::PadDown);
    step(awl::PadY);
    settle();
    check(gDialogTask->dialog.status != DialogContents::Idle, "Item help did not open");
    step(awl::PadB);
    settle();
    step(awl::PadB);
    answer(false);
    step(awl::PadA);
    check(bag.Quantity(31) == first - 1, "First selection did not reserve one crop");
    if (!inspect) {
        step(awl::PadB);
        check(bag.Quantity(31) == first, "Backing up lost the first parent");
        step(awl::PadA);
        step(0, awl::PadRight);
        step(awl::PadA);
        check(bag.Quantity(43) == second - 1, "Second selection did not reserve a crop");
    }

    // Decline the original selection, then choose whether to abandon it.
    answer(false);
    answer(cancel);
    if (!cancel) {
        check(bag.Quantity(31) == (inspect ? first : first - 1) && bag.Quantity(43) == second,
              "Resuming selection did not return exactly the current item");
        step(awl::PadA);
        answer(true);
    }
    closeRoomMenu(scenes);
    check(gRuntimeState->field0C == (cancel ? 1 : 0), "Wrong crop selection outcome");
    if (cancel) {
        check(bag.Quantity(31) == first && bag.Quantity(43) == second,
              "Canceling crop selection did not restore the rucksack");
    } else {
        check(bag.Quantity(31) == first - 1 && bag.Quantity(43) == (inspect ? second : second - 1),
              "Tartan did not receive the selected quantities");
        check(gRuntimeState->field3C == 31 && gRuntimeState->field40 == (inspect ? 0 : 43) &&
                  gRuntimeState->coordinates.x == (inspect ? 0 : 1),
              "Selection returned the wrong crops or cursor to Tartan");
    }
    check(low == lowArenaAllocationCount && high == highArenaAllocationCount,
          "Closing crop selection leaked menu resources");
}

void checkBreeding(SceneController& scenes, SaveGame& save) {
    save.rooms[0] = 13;
    gClock->Set(1, 0, 0, 0, 6, 0, 0);
    auto& bag = save.rucksack;
    check(bag.ChangeAt(31, 2, -1, 0, 0) && bag.ChangeAt(43, 1, -1, 0, 1),
          "Could not fill the rucksack");
    for (auto mode : {Selection::Cross, Selection::Inspect}) {
        run(scenes, bag, mode, true);
        run(scenes, bag, mode, false);
    }
}
} // namespace

int main(int argc, char** argv) {
    return menu_test::boot(argc, argv, "breeding", checkBreeding);
}
