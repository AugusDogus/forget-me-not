#ifndef GAME_SCENE_H
#define GAME_SCENE_H

#include "game/Task.h"

struct CookingData;
struct SceneModule;

struct Scene {
#ifdef AWL_HOST
    explicit Scene(s32 scene = -1);
    s32 id;
    u32 state;
    void (Scene::*callback)();
    void Idle();
    void WaitForFade();
    virtual ~Scene();
    virtual s32 Leave();
#else
    u8 data[0x14];

    virtual ~Scene();
    virtual void Leave();
#endif
    virtual void BeginFrame(u32 events);
    virtual void EndFrame(u32 events);
};

#ifdef AWL_HOST
struct SceneController;
extern "C" SceneController* gSceneController;
struct SceneController : Task, Singleton<SceneController, &gSceneController> {
    virtual ~SceneController();
    s32 EndUpdate(u32 events);
    s32 Tick(u32 events);
#else
struct SceneController : Task {
#endif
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
