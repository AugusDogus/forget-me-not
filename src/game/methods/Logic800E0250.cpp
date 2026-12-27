#include "game/Memory.h"
#include "game/Task.h"

#ifdef AWL_HOST
#include "game/MapMenu.h"
#include "game/RucksackWindow.h"
#include "sdk/world.h"
#else
struct ConsoleScene {
    u8 data[0x14];
    ConsoleScene(s32);

    virtual ~ConsoleScene() {}

    virtual s32 Update();
    virtual void BeginFrame(u32);
    virtual void EndFrame(u32);
};

struct EffectManager {
    u8 data[0x18];
    EffectManager();
    ~EffectManager();
};

struct MenuTransition {
    s32 current, next, state;
    s32 fields[3];

    MenuTransition() : current(32), next(32), state(0) {
        fields[0] = fields[1] = fields[2] = 0;
    }
};

struct RucksackScene : ConsoleScene {
    Task* first;
    Task* second;
    EffectManager* effects;
    s32 mode, active;
    MenuTransition firstMenu, secondMenu;

    RucksackScene(s32 scene, s32 mode);
    virtual ~RucksackScene();
    virtual s32 Update();
};
#endif

extern "C" {
#ifdef AWL_HOST
bool SwitchRucksackSceneMenu(RucksackScene*, s32);
s32 UpdateRucksackScene(RucksackScene*);
#else
s32 SwitchRucksackSceneMenu(RucksackScene*, s32);
#endif
void ReleaseRucksackResources();
void ReleaseMapMenuResources();
}

RucksackScene::RucksackScene(s32 scene, s32 initialMode)
#ifdef AWL_HOST
    : Scene(scene), first(NULL), second(NULL), effects(AwlCreateWorldEffects()) {
#else
    : ConsoleScene(scene), first(NULL), second(NULL) {
    effects = new ("SceneConsoleRucksack.cpp", 32) EffectManager;
#endif
    switch (initialMode) {
    case 0:
    case 1:
    case 3:
        SwitchRucksackSceneMenu(this, 0);
        break;
    case 2:
    case 4:
        SwitchRucksackSceneMenu(this, 1);
        break;
    default:
        return;
    }
    mode = initialMode;
}

RucksackScene::~RucksackScene() {
    ReleaseRucksackResources();
    ReleaseMapMenuResources();
    if (first) {
        delete first;
        first = NULL;
    }
    if (second) {
        delete second;
        second = NULL;
    }
    if (effects) {
#ifdef AWL_HOST
        AwlDestroyWorldEffects(effects);
#else
        delete effects;
#endif
        effects = NULL;
    }
}

#ifdef AWL_HOST
s32 RucksackScene::Leave() { return UpdateRucksackScene(this); }
#endif
