#include "game/Scene.h"
#include "game/Field.h"
#ifdef AWL_HOST
#include "game/AnimalActors.h"
#include "game/EventInterpreter.h"
#include "game/FrameEvents.h"
#include "game/SaveGame.h"
#endif

extern "C" {
#ifdef AWL_HOST
void SetTimeBeforeChapterStart(GameTime*);
void PlaceBirdAtCoopSpawn(AnimalActors*, s32);
bool RequestChapterEndEvent(EventManager*);
#else
void SetTimeBeforeChapterStart(void*);
void PlaceBirdAtCoopSpawn(void*, s32);
void RequestChapterEndEvent(void*);
extern void* gAnimalActors;
extern void* gEventManager;
extern void* gSaveGame;
extern void* gClockAlias;
#endif

void PrepareChapterEnding(SceneController* controller) {
#ifdef AWL_HOST
    s32& event = gSaveGame->player.carried;
#else
    s32& event = Field<s32>(gSaveGame, 0x11CC8);
#endif
    switch (event) {
    case 0x3A:
    case 0x3B:
        event = 0;
        break;
    case 0x30:
    case 0x31:
    case 0x32:
    case 0x33:
    case 0x34:
    case 0x35:
    case 0x36:
    case 0x37:
        PlaceBirdAtCoopSpawn(gAnimalActors, event);
        event = 0;
        break;
    }
    controller->restrictTasks = true;
#ifdef AWL_HOST
    SetTimeBeforeChapterStart(gClock);
#else
    SetTimeBeforeChapterStart(gClockAlias);
#endif
    RequestChapterEndEvent(gEventManager);
}
}
