#ifndef GAME_SHORTCUT_H
#define GAME_SHORTCUT_H

#include "game/IconElement.h"
#include "game/MenuIcon.h"
#include "game/Rucksack.h"

struct PlayerStatus;
struct Shortcut;

struct ShortcutDraw : DrawTask {
    explicit ShortcutDraw(Shortcut* menu) : owner(menu) {}

    virtual s32 Draw(u32);
    Shortcut* owner;
};

struct Shortcut : Task {
    Shortcut();
    virtual ~Shortcut();
    virtual s32 BeginUpdate(u32 events);
    virtual s32 Draw(u32 events);

    Agc* resource;
    Rucksack* inventory;
    PlayerStatus* skills;
    void* sound;
    ConsoleItem panel;
    IconElement previous, next;
    MenuTextLabel categoryName, itemName;
    ConsoleItem empty;
    MenuIcon items[3];
    ShortcutDraw draw;
    s32 page;
    s32 cursor[7];
    Point panelAnchor, categoryAnchor, nameAnchor;
    Point currentAnchor, previousAnchor, nextAnchor;
    Point leftAnchor, rightAnchor;
    Point offset;
    s32 selected;
    u8 active;
};

#endif
