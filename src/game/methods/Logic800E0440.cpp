#include "game/Scene.h"
#include "game/Memory.h"
#include "game/TextureBlocks.h"
#include "game/Agc.inl"
#include "game/ConsoleIcon.h"
#include "game/VectorMath.h"

#ifdef AWL_HOST
#include "game/MapMenu.h"
#include "game/RucksackWindow.h"
typedef RucksackMenu RucksackTask;
typedef MapMenu SelectionTask;
#else
struct RucksackTask : Task {
    RucksackTask(bool);
    virtual ~RucksackTask();
    virtual s32 BeginUpdate(u32);
    u8 state[0x5b2c - sizeof(Task)];
};

struct SelectionTask : Task {
    SelectionTask(bool);
    virtual ~SelectionTask();
    virtual s32 BeginUpdate(u32);
    u8 state[0xd60 - sizeof(Task)];
};

struct MenuTransition {
    s32 current, next, state;
    s32 fields[3];
};

struct RucksackScene : Scene {
    RucksackTask* first;
    SelectionTask* second;
    void* effects;
    s32 mode, active;
    MenuTransition firstMenu, secondMenu;
};
#endif

extern "C" {
extern SceneController* gSceneController;
void LoadRucksackResources();
void LoadMapMenuResources();
bool PollRucksackMenuResult(RucksackTask*, MenuTransition*);
bool PollMapMenuResult(SelectionTask*, MenuTransition*);
bool SwitchRucksackSceneMenu(RucksackScene*, s32);

s32 UpdateRucksackScene(RucksackScene* self) {
    bool changed = false;
    s32 next = 32;
    if (self->first) {
        if (PollRucksackMenuResult(self->first, &self->firstMenu)) {
            delete self->first;
            self->first = NULL;
#ifdef AWL_HOST
            next = self->firstMenu.destination;
#else
            next = self->firstMenu.next;
#endif
            changed = true;
        }
    } else if (self->second) {
        if (PollMapMenuResult(self->second, &self->secondMenu)) {
            delete self->second;
            self->second = NULL;
#ifdef AWL_HOST
            next = self->secondMenu.destination;
#else
            next = self->secondMenu.next;
#endif
            changed = true;
        }
    }
    if (changed) {
        switch (self->mode) {
        case 0:
        case 3:
            if (SwitchRucksackSceneMenu(self, next)) {
                gSceneController->Return();
            }
            break;
        case 1:
        case 2:
        case 4:
        default:
            gSceneController->Return();
            break;
        }
    }
    return 0;
}

bool SwitchRucksackSceneMenu(RucksackScene* self, s32 menu) {
    switch (menu) {
    case 0:
        LoadRucksackResources();
#ifdef AWL_HOST
        self->first = new ("SceneConsoleRucksack.cpp", 157) RucksackInventory;
#else
        self->first = new ("SceneConsoleRucksack.cpp", 157) RucksackTask(true);
#endif
        gTasks->Register(self->first, 0xe001);
        self->active = 0;
        break;
    case 1:
        LoadMapMenuResources();
#ifdef AWL_HOST
        self->second = new ("SceneConsoleRucksack.cpp", 164) MapMenu;
#else
        self->second = new ("SceneConsoleRucksack.cpp", 164) SelectionTask(true);
#endif
        gTasks->Register(self->second, 0xe001);
        self->active = 1;
        break;
    case 32:
        return true;
    }
    return false;
}
}

extern "C" {
extern MenuIconKey consoleIconKeys[];
extern Agc* activeMenu;
}

ConsoleIcon::ConsoleIcon(s32 number, f32 z)
    : id(number), depth(z), visible(true), group(activeMenu), animation(activeMenu) {
    MenuIconKey* key = &consoleIconKeys[id];
    group.Select(key->root, key->group);
    Vec position = {0.0f, 0.0f, z};
    CopyVector(&group.position, &position);
    animation.Select(key->root);
    Vec animatedPosition = {0.0f, 0.0f, z};
    CopyVector(&animation.position, &animatedPosition);
}

// The unreferenced pair between the position and scale templates appears to be two more Vecs.
static const Vec iconVectors[2] = {};
