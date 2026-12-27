#include "disc.h"
#include "game/DayTimer.h"
#include "game/FileUpdater.h"
#include "game/Frame.h"
#include "game/FrameEvents.h"
#include "game/MessagePlayer.h"
#include "game/Preload.h"
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#include "game/Scene.h"
#include "game/Screen.h"
#include "game/ScreenProjection.h"
#include "game/Weather.h"
#include "game/Wind.h"
#include "pad.h"
#include "sdk/aram.h"
#include "sdk/card.h"
#include "sdk/dvd.h"
#include "sdk/os.h"
#include "wlp1/CardMenu.h"
#include "wlp1/SaveSlot.h"
#include "wlp1/SystemScene.h"

#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <stdexcept>

void InitializeGame();
extern "C" {
void InitializeFirstChapterSave();
void InitializeCardMenuAtlas();
void LoadCardMenuGraphics();
void ReleaseCardMenuGraphics();
extern CardConsole::Menu* activeCardMenu;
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

struct Directory {
    char path[64] = "/tmp/awl-save-menu-XXXXXX";
    Directory() { check(mkdtemp(path), "Could not create private card directory"); }
    ~Directory() {
        std::error_code error;
        std::filesystem::remove_all(path, error);
    }
};

enum class Action { Create, Overwrite, Load };

void runMenu(const Directory& directory, Action action) {
    awl::card::mount(directory.path);
    const auto low = lowArenaAllocationCount, high = highArenaAllocationCount;
    LoadCardMenuGraphics();
    const bool load = action == Action::Load;
    Task* task = load ? CreateCardLoadMenu() : CreateCardSaveMenu(__FILE__, __LINE__);
    check(task && activeCardMenu, "Card menu did not start");
    auto& menu = *activeCardMenu;
    check(menu.mode == (load ? CardMenuScreen::Load : CardMenuScreen::Save), "Wrong card menu mode");
    gTasks->Register(task, 0xe001);
    const auto& choice = gDialogTask->dialog.playback.menu;
    bool confirmed = false, progress = false;
    for (int frame = 0; frame < 480 && !menu.finished; ++frame) {
        progress = progress || menu.gauge.count > 0;
        if (choice.state == &choiceMenuStateHandlers[ChoiceState::Active] && !confirmed) {
            check((action == Action::Create && menu.state == CardMenuScreen::WaitCreate) ||
                  (action == Action::Overwrite && menu.state == CardMenuScreen::WaitOverwrite),
                  "Unexpected memory card prompt");
            check(choice.count == 2 && choice.selected == 1, "Card prompt should default to No");
            step(0, awl::PadStickUp);
            check(choice.selected == 0, "Could not select Yes");
            confirmed = true;
        } else {
            step(frame % 15 == 0 ? awl::PadA : 0);
        }
    }
    check(menu.finished && menu.transition.mode == (load ? 0x21 : 0x20), "Card menu failed to exit");
    check(load || (confirmed && progress), "Save skipped the prompt or transfer gauge");
    check(IsSaveSlotOccupied(menu.file, 0) && !IsSaveSlotOccupied(menu.file, 1),
          "The save should occupy the first slot only");
    delete task;
    ReleaseCardMenuGraphics();
    check(!activeCardMenu && low == lowArenaAllocationCount && high == highArenaAllocationCount,
          "Card menu retained allocations after exit");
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
    DayTimer day;
    gDayTimer = &day;
    Weather weather;
    Wind::Manager wind;
    RuntimeState runtime;
    Directory directory;
    SceneController scenes;
    InitializeCardMenuAtlas();
    {
        SaveGame save;
        InitializeFirstChapterSave();
        scenes.currentScene = 31;
        scenes.lastScene = 6;
        scenes.Enter(31);
        std::memcpy(save.names.names[0], "Anna", 5);
        save.money.amount.value = 4321;
        runMenu(directory, Action::Create);
        save.money.amount.value = 5123;
        gClock->ticks = 47000;
        runMenu(directory, Action::Overwrite);
    }
    {
        SaveGame restored;
        gClock->ticks = 0;
        scenes.currentScene = 0;
        scenes.lastScene = -1;
        scenes.Enter(0);
        runMenu(directory, Action::Load);
        check(restored.money.amount.value == 5123 && gClock->ticks == 47000 &&
              !std::memcmp(restored.names.names[0], "Anna", 5),
              "Loading the overwritten slot did not restore the player, money and time");
    }
    gDayTimer = nullptr;
} catch (const std::exception& error) {
    std::cerr << "Save menu test failed. " << error.what() << '\n';
    return 1;
}
