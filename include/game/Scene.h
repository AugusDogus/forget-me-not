#ifndef GAME_SCENE_H
#define GAME_SCENE_H

#include "game/Task.h"

struct CookingData;
struct SceneModule;

struct Scene {
    u8 data[0x14];

    virtual ~Scene();
    virtual void Leave();
    virtual void BeginFrame(u32 events);
    virtual void EndFrame(u32 events);
};

struct SceneController : Task {
    SceneController();
    s32 BeginUpdate(u32 events);
    void Update(u32 events);
    int Leave();
    void Request(int scene, bool flag);
    void Return();
    void Request(int scene, int mode, bool flag);
    void Load(int scene);
    void Enter(int scene);

    Scene* current;
    void* field50;
    u32 interval;
    int nextScene, currentScene, lastScene;
    int nextMode, currentMode, lastMode;
    SceneModule* module;
    void* bss;
    bool flag;
    bool restrictTasks;
    u32 transitionEvents;
    CookingData* cooking;
};

u32 SceneInterval(int scene);
void SetPadRepeat(u32 interval);
bool IsPairedScene(int scene);
bool IsConsoleScene(int scene);
bool IsMinigameScene(int scene);

#endif
