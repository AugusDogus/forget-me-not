#pragma once

#include "disc.h"
#include "game/Camera.h"
#include "game/EventInterpreter.h"
#include "game/FileUpdater.h"
#include "game/Frame.h"
#include "game/FrameEvents.h"
#include "game/MessagePlayer.h"
#include "game/Preload.h"
#include "game/ResidentSlots.h"
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#include "game/Scene.h"
#include "game/Screen.h"
#include "game/ScreenProjection.h"
#include "game/ShadowManager.h"
#include "game/Task.h"
#include "pad.h"
#include "sdk/aram.h"
#include "sdk/boot.h"
#include "sdk/dvd.h"
#include "sdk/gx.h"
#include "sdk/os.h"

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
extern ConversationWindow* gDialogTask;
extern awl::PadState padCopyStatus[4];
extern u32 lowArenaAllocationCount, highArenaAllocationCount;
}

namespace menu_test {
class PlayerModel {
public:
    PlayerModel() {
        LoadChapterCharacterModel(0);
        LoadMotionSlot(GetChapterMotionBank(0), 0);
    }
    PlayerModel(const PlayerModel&) = delete;
    PlayerModel& operator=(const PlayerModel&) = delete;
    ~PlayerModel() {
        ReleaseMotionSlot(GetChapterMotionBank(0));
        ReleaseChapterCharacterModel(0);
    }
};

inline void check(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

inline void step(u32 pressed = 0, u32 repeat = 0) {
    padCopyStatus[0].pressed = pressed;
    padCopyStatus[0].repeat = repeat;
    gTasks->BeginUpdate(0);
    gTasks->UpdateQueue::Update(0);
    gTasks->UpdateQueue::Clear();
    gScreen->BeginFrame();
    QueueDrawPasses();
    gTasks->DrawQueue::Draw(0);
    gTasks->DrawQueue::Clear();
    awl::os::waitForRetrace();
    AdvanceFrame();
}

inline void settle() {
    for (int i = 0; i < 25; ++i) step();
}

inline void openRoomMenu(SceneController& scenes, int id) {
    scenes.currentScene = 6;
    scenes.Request(id, false);
    scenes.Update(0);
    const auto before = awl::gx::stats();
    settle();
    const auto after = awl::gx::stats();
    check(scenes.current && scenes.current->id == id && after.draws > before.draws &&
              after.unsupported == before.unsupported, "Room menu did not draw");
}

inline void closeRoomMenu(SceneController& scenes) {
    scenes.Leave();
    check(scenes.nextScene == -2 && scenes.lastScene == 6, "Menu did not return to the room");
    scenes.Load(0);
}

inline void answer(bool yes) {
    const auto& choice = gDialogTask->dialog.playback.menu;
    const auto active = &choiceMenuStateHandlers[ChoiceState::Active];
    for (int i = 0; i < 120 && choice.state != active; ++i) step();
    check(choice.state == active && choice.count == 2, "The confirmation prompt did not open");
    const int option = yes ? 0 : 1;
    if (choice.selected != option) step(0, yes ? awl::PadStickUp : awl::PadStickDown);
    check(choice.selected == option, "Could not select the requested answer");
    step(awl::PadA);
    settle();
}

inline int boot(int argc, char** argv, const char* name, void (*test)(SceneController&, SaveGame&)) try {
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
    AwlCreateEraseManager(name, 1);
    EventManager events;
    ShadowManager shadows;
    Camera camera;
    AwlCreateIconManager(name, 2);
    ResidentSlots residents;
    LoadCommonFaceAnimations();
    test(scenes, save);
    ReleaseSharedFaceAnimations();
    AwlDestroyIconManager();
    return 0;
} catch (const std::exception& error) {
    std::cerr << name << " test failed. " << error.what() << '\n';
    return 1;
}
} // namespace menu_test
