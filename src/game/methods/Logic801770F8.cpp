#include "game/CookingData.h"
#include "game/Directions.h"
#include "game/Dvd.h"
#include "game/Memory.h"
#include "game/TaskCallbacks.inl"

static Vec sceneNorth = axisNorth;
static Vec sceneSouth = axisSouth;
static Vec sceneWest = axisWest;
static Vec sceneEast = axisEast;

#ifdef AWL_HOST
#include "game/Scene.h"

extern "C" {
void IdleSceneState();
s32 UpdateBaseScene();
void DrawBaseScene();
void ResetBaseScene();
s32 UpdateInitializationScene();
s32 UpdateChapterTransitionScene();
s32 TickSceneController();
s32 EndSceneControllerUpdate();
}

Scene::Scene(s32 scene) : id(scene), state(0), callback(&Scene::Idle) {}
Scene::~Scene() {}
void Scene::Idle() { IdleSceneState(); }
s32 Scene::Leave() { return UpdateBaseScene(); }
void Scene::BeginFrame(u32) { DrawBaseScene(); }
void Scene::EndFrame(u32) { ResetBaseScene(); }

struct SceneServiceA : Scene {
    SceneServiceA() : Scene(0) {}
    s32 Leave() { return UpdateInitializationScene(); }
};
struct SceneServiceB : Scene {
    SceneServiceB() : Scene(2) {}
    s32 Leave() { return UpdateChapterTransitionScene(); }
};

// Native virtual entries for the three slots bound by SceneControllerTables.
s32 SceneController::BeginUpdate(u32) { return Leave(); }
s32 SceneController::EndUpdate(u32) { return EndSceneControllerUpdate(); }
s32 SceneController::Tick(u32) { return TickSceneController(); }
#else
struct SceneTask : Task {
    virtual ~SceneTask() {}

    // Draw and update keep their independent unlink callbacks.
    using ScheduledTask::Unlink;
};

struct SceneHandle {
    void* current;

    SceneHandle() : current(NULL) {}

    virtual ~SceneHandle() {}
};

struct ActiveScene : SceneHandle {
    virtual ~ActiveScene() {}
};

struct SceneController;
extern SceneController* gSceneController;

struct SceneController : SceneTask, Singleton<SceneController, &gSceneController> {
    SceneController();
    virtual ~SceneController();
    virtual s32 BeginUpdate(u32 events);
    virtual s32 EndUpdate(u32 events);
    virtual s32 Tick(u32 events);

    ActiveScene current;
    u32 interval;
    int nextScene, currentScene, lastScene;
    int nextMode, currentMode, lastMode;
    u32 field70, field74;
    bool flag;
    bool restrictTasks;
    u32 transitionEvents;
    CookingData* cooking;
};

struct SceneService {
    u8 data[0x14];
    virtual ~SceneService();
};

struct SceneServiceA : SceneService {
    SceneServiceA();
};

struct SceneServiceB : SceneService {
    SceneServiceB();
};
#endif

extern "C" {
SceneServiceA* initializationScene;
SceneServiceB* chapterTransitionScene;
void OSSetStringTable(void*);
}

SceneController::SceneController()
#ifdef AWL_HOST
    : Singleton<SceneController, &gSceneController>(this), current(NULL), field50(NULL),
      interval(1), nextScene(-1), currentScene(-1), lastScene(-1), nextMode(-1),
      currentMode(-1), lastMode(-1), module(NULL), bss(NULL), flag(false),
      restrictTasks(false), transitionEvents(0), cooking(NULL) {
#else
    : Singleton<SceneController, &gSceneController>(this), nextScene(-1), currentScene(-1),
      lastScene(-1), nextMode(-1), currentMode(-1), lastMode(-1), field70(0), field74(0),
      flag(false), restrictTasks(false), transitionEvents(0), cooking(NULL) {
#endif
#ifndef AWL_HOST
    // Only the PowerPC module linker uses the debug string table.
    {
        DvdFile file("wls.str", 2);
        if ((s32)file.Size() > 0) {
            u8* strings = new ("SystemTask.cpp", 224) u8[file.Size()];
            file.Read(strings, file.Size(), 0);
            OSSetStringTable(strings);
        }
    }
#endif
    initializationScene = new ("SystemTask.cpp", 240) SceneServiceA;
    chapterTransitionScene = new ("SystemTask.cpp", 241) SceneServiceB;
}

SceneController::~SceneController() {
    delete initializationScene;
    initializationScene = NULL;
    delete chapterTransitionScene;
    chapterTransitionScene = NULL;
    if (cooking) {
        cooking->Clear();
        delete cooking;
        cooking = NULL;
    }
}
