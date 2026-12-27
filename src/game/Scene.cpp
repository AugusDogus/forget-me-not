#include "game/Scene.h"
#include "game/FrameEvents.h"

void SceneController::Update(u32 events) {
    if (nextScene == -2) {
        int scene = currentScene;
        int mode = currentMode;
        currentScene = lastScene;
        currentMode = lastMode;
        lastScene = scene;
        lastMode = mode;
        transitionEvents = events;
        Load(currentScene);
        Enter(currentScene);
        nextScene = -1;
        nextMode = -1;
    } else if (nextScene != -1) {
        lastScene = currentScene;
        lastMode = currentMode;
        currentScene = nextScene;
        currentMode = nextMode;
        transitionEvents = events;
        Load(currentScene);
        Enter(currentScene);
        nextScene = -1;
        nextMode = -1;
    }
    current->BeginFrame(events);
}

int SceneController::Leave() {
    current->Leave();
    return 0;
}

static inline void SignalTransition(int scene, const SceneController* controller) {
    SignalSceneChange();
    if (IsPairedScene(scene) && IsPairedScene(controller->currentScene)) {
        SignalScenePair();
    }
}

void SceneController::Request(int scene, bool flag) {
    this->flag = flag;
    nextScene = scene;
    if (scene == 4) {
        nextMode = 1;
    } else if (scene == 13) {
        nextMode = 1;
    }
    SignalTransition(scene, this);
}

void SceneController::Return() {
    nextScene = -2;
    SignalSceneChange();
    if (IsPairedScene(lastScene) && IsPairedScene(currentScene)) {
        SignalScenePair();
    }
}

void SceneController::Request(int scene, int mode, bool flag) {
    this->flag = flag;
    nextScene = scene;
    nextMode = mode;
    SignalTransition(scene, this);
}
