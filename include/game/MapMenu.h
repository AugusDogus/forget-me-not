#ifndef GAME_MAP_MENU_H
#define GAME_MAP_MENU_H

#include "game/ConsoleMenu.h"
#include "game/MenuRenderer.h"
#include "game/RucksackScene.h"

struct MapMarker {
    Point position;
    s32 message, name;
};

struct MapMenu : Task, virtual MenuDialog {
    MapMenu();
    virtual ~MapMenu();
    virtual s32 BeginUpdate(u32);
    virtual void OnStart(const MenuRequest&);
    virtual void OnFinish(const s32&) {}
    void Finish(s32 sound);

    ConsoleItem map;
    NamedLabel cursor;
    ConsoleItem player, partner, resident, child, first, second;
    MapMarker markers[15];
    s32 count, selected;
    bool hovering;
    MenuPhase state;
    bool finished;
    MenuTransition transition;
};

#endif
