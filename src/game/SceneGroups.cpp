#include "game/Scene.h"

void SceneController::Enter(int scene) {
    TaskManager* const tasks = gTasks;
    tasks->blocked.Clear();
    if (IsConsoleScene(scene)) {
        tasks->Block(0x5000);
        tasks->Block(0x6000);
        tasks->Block(0x7000);
        tasks->Block(0x8000);
        tasks->Block(0x9000);
        tasks->Block(0xA000);
        tasks->Block(0xB000);
        tasks->Block(0xC000);
    } else if (IsMinigameScene(scene)) {
        tasks->Block(0x5000);
        tasks->Block(0x6000);
        tasks->Block(0x7000);
        tasks->Block(0x8000);
        tasks->Block(0x9000);
        tasks->Block(0xB000);
        tasks->Block(0xC000);
    } else if (restrictTasks) {
        tasks->Block(0x5000);
        tasks->Block(0x8000);
        tasks->Block(0x9000);
        tasks->Block(0xB000);
    }
}
