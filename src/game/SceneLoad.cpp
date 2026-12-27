#include "game/Scene.h"
#include "game/Memory.h"
#include "game/Frame.h"
#include "game/Dvd.h"
#include "game/CookingData.h"
#include "game/Directions.h"

#ifdef AWL_HOST
#include "game/RucksackScene.h"
#include "game/SaveGame.h"
#include "sdk/modules.h"
#include "sdk/world.h"
#include <stdlib.h>
#else
struct SceneModule {
    u8 info[0x20];
    u32 bssSize;
    u8 links[0x10];
    void (*prolog)();
    void (*epilog)();
};
struct WorldState : Task {
    WorldState();
    virtual s32 BeginUpdate(u32);
    u8 data[0x2A394 - sizeof(Task)];
};

struct WorldControl {
    virtual ~WorldControl();
};

struct WorldMode : WorldControl {
    WorldMode();
    u8 data[0x568 - sizeof(WorldControl)];
    s32 mode;
    bool active;
    u8 tail[0x2B];
};
#endif

#ifdef AWL_HOST
extern "C" s32 UpdateShutdownScene();
struct Scene1 : Scene {
    Scene1() : Scene(1) {}
    s32 Leave() { return UpdateShutdownScene(); }
};
#else
struct Scene1 : Scene {
    Scene1();
};
#endif

#ifndef AWL_HOST
struct Scene4 : Scene {
    Scene4(u32 events);
    u8 data[0x50 - sizeof(Scene)];
};
#endif

#ifdef AWL_HOST
typedef RucksackScene Scene17;
#else
struct Scene17 : Scene {
    Scene17(int id, int mode);
    u8 data[0x5C - sizeof(Scene)];
};
#endif

extern "C" {
extern Scene* initializationScene;
extern Scene* chapterTransitionScene;
#ifndef AWL_HOST
extern WorldState* gSaveGame;
extern WorldMode* gRuntimeState;
#endif
s32 CheckArenaFragmentation();
BOOL OSLink(SceneModule*, void*);
BOOL OSUnlink(SceneModule*);
}

// This file shares the per-unit direction table used by Directions.cpp.
static Vec directions[4] = {axisNorth, axisSouth, axisWest, axisEast};

static inline void LinkScene(SceneModule*& module, void*& bss, char* name) {
#ifdef AWL_HOST
    module = new ("SystemTask.cpp", 0x88) SceneModule(name);
    bss = NULL;
    if (!OSLink(module, bss)) {
        abort();
    }
#else
    DvdFile file(name, 2);
    module = static_cast<SceneModule*>(
        Allocate((file.Size() + 31) & ~31U, "SystemTask.cpp", 0x88));
    file.Read(module, file.Size(), 0);
    bss = Allocate((module->bssSize + 31) & ~31U, "SystemTask.cpp", 0x8F);
    OSLink(module, bss);
#endif
}

void SceneController::Load(int scene) {
    interval = SceneInterval(scene);
    SetFrameInterval(interval);
    SetPadRepeat(interval);
    if (current != initializationScene && current != chapterTransitionScene) {
        delete current;
    }

    if (module != NULL) {
        module->epilog();
#ifdef AWL_HOST
        if (!OSUnlink(module)) {
            abort();
        }
        delete module;
#else
        OSUnlink(module);
        Release(module);
        Release(bss);
#endif
        module = NULL;
        bss = NULL;
    }

    bool needCooking = false;
    if (scene == 6) {
        if (currentMode == 3 || currentMode == 4) {
            needCooking = true;
        }
    } else if (scene == 37) {
        needCooking = true;
    }
    if (needCooking) {
        if (cooking == NULL) {
            cooking = new ("SystemTask.cpp", 0x1B4) CookingData;
            cooking->Load();
        }
    } else if (cooking != NULL) {
        cooking->Clear();
        delete cooking;
        cooking = NULL;
    }

    switch (scene) {
    case 42:
        if (lastScene != 41 && lastScene != 46) {
            delete gSaveGame;
#ifdef AWL_HOST
            AwlDestroyRuntimeState();
#else
            delete gRuntimeState;
#endif
        }
        break;
    case 43: {
#ifdef AWL_HOST
        new ("SystemTask.cpp", 0x1E2) SaveGame;
        AwlCreateRuntimeState("SystemTask.cpp", 0x1E3, 1);
#else
        new ("SystemTask.cpp", 0x1E2) WorldState;
        WorldMode* world = new ("SystemTask.cpp", 0x1E3) WorldMode;
        world->mode = 1;
        world->active = false;
#endif
        break;
    }
    case 44: {
#ifdef AWL_HOST
        new ("SystemTask.cpp", 0x1EA) SaveGame;
        AwlCreateRuntimeState("SystemTask.cpp", 0x1EB, 2);
#else
        new ("SystemTask.cpp", 0x1EA) WorldState;
        WorldMode* world = new ("SystemTask.cpp", 0x1EB) WorldMode;
        world->mode = 2;
        world->active = false;
#endif
        break;
    }
    }

    switch (scene) {
    case 0:
        current = initializationScene;
        break;
    case 1:
        current = new ("SystemTask.cpp", 0x210) Scene1;
        break;
    case 2:
        current = chapterTransitionScene;
        break;
    case 4:
#ifdef AWL_HOST
        current = AwlCreateWorldScene(transitionEvents);
#else
        current = new ("SystemTask.cpp", 0x212) Scene4(transitionEvents);
#endif
        break;
    case 17:
        current = new ("SystemTask.cpp", 0x215) Scene17(17, 0);
        break;
    case 18:
        current = new ("SystemTask.cpp", 0x216) Scene17(18, 2);
        break;
    case 6:
        LinkScene(module, bss, "wlp2.rel");
        module->prolog();
        break;
    case 19: case 20: case 21: case 22: case 23:
    case 24: case 25: case 26: case 27: case 28:
    case 29: case 30: case 31: case 32: case 33:
    case 34: case 35: case 36: case 37: case 38:
    case 39: case 40: case 41: case 42: case 43:
    case 44: case 45: case 46:
        LinkScene(module, bss, "wlp1.rel");
        module->prolog();
        break;
    case 7:
    case 8:
    case 9:
        LinkScene(module, bss, "wlp0.rel");
        module->prolog();
        break;
    }
    CheckArenaFragmentation();
}
