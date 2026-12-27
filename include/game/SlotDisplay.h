#ifndef GAME_SLOT_DISPLAY_H
#define GAME_SLOT_DISPLAY_H

#include "game/ClockLabel.h"

namespace SlotDisplay {
struct Screen : Task {
    Screen();
    virtual ~Screen();
    virtual s32 BeginUpdate(u32 events);
    virtual s32 EndUpdate(u32 events);
    virtual s32 Tick(u32 events);
    virtual s32 Draw(u32 events);
    void Initialize();
    void Refresh();

    s32 slots[4];
    s32 selection;
    s32 previous[4];
    s32 lastSelection;
    ConsoleItem buttons[4];
    ConsoleItem icons[4];
    ConsoleItem selectionButton;
    ConsoleItem selectionIcon;
    ConsoleItem border;
    ConsoleItem selectionBorder;
    ClockLabel clock;
    bool showSelection;
    Agc* resource;
};
} // namespace SlotDisplay

#endif
