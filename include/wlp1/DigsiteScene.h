#ifndef WLP1_DIGSITE_SCENE_H
#define WLP1_DIGSITE_SCENE_H

#include "game/Scene.h"

struct EffectManager;
struct RucksackMenu;

struct SceneConsoleDigsite : Scene {
    explicit SceneConsoleDigsite(s32 scene);
    virtual ~SceneConsoleDigsite();
    virtual s32 Leave();

    RucksackMenu* menu;
    EffectManager* effects;
};

#endif
