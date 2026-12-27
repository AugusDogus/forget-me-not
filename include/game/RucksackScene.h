#ifndef GAME_RUCKSACK_SCENE_H
#define GAME_RUCKSACK_SCENE_H

#include "game/Scene.h"

struct EffectManager;
struct RucksackMenu;
struct MapMenu;

enum MenuPhase { StartFadeIn, FadingIn, StartInput, Input, StartFadeOut, FadingOut, Closing };

struct MenuTransition {
    MenuTransition() : current(32), destination(32), exitMode(0), savedCursor(0), field10(0), field14(0) {}

    s32 current, destination, exitMode, savedCursor, field10, field14;
};

struct RucksackScene : Scene {
    RucksackScene(s32 scene, s32 initialMode);
    virtual ~RucksackScene();
    virtual s32 Leave();

    RucksackMenu* first;
    MapMenu* second;
    EffectManager* effects;
    s32 mode, active;
    MenuTransition firstMenu, secondMenu;
};

#endif
