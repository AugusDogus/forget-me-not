#ifndef WLP2_ROOM_TELEVISION_H
#define WLP2_ROOM_TELEVISION_H

#include "game/ConsoleMenu.h"
#include "game/Gpl.h"
#include "game/MenuTab.h"

struct Weather;
struct BroadcastSchedule;

struct ConsoleResult {
    s32 current, next, status;
    s32 args[3];
};

// Native task links, the dialog base and the four tabs all contain pointers.
// Share this layout across the recovered television handlers.
struct RoomTelevision : Task, virtual MenuDialog {
    enum { StartFadeIn, FadeIn, OpenMenu, Menu, StartFadeOut, FadeOut, Finish };
    enum Channel { Weather, Right, Bottom, Left };
    enum Region { First, Second };

    RoomTelevision(GplResource* model);
    virtual ~RoomTelevision();
    s32 BeginUpdate(u32);
    s32 Draw(u32);
    void OnStart(const MenuRequest&);
    void OnFinish(const s32&);

    MenuDialog* dialog;
    ::Weather* weather;
    BroadcastSchedule* reports;
    GplResource* model;
    MenuTab icons[4];
    s32 state;
    s32 channel, nextChannel;
    s32 region, forecast;
    ConsoleResult result;
    bool finished;
};

struct RoomAudio : Task {
    void* master;
    void* archives;
    void* tracks;
};

extern "C" {
const char* GetSoundStreamPrefix(s32);
void* FindNextStreamGroupByName(void*, const char*, void*);
}

#endif
