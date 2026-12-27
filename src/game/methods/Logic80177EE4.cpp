#include "game/Scene.h"
#include "game/Field.h"

extern "C" {
void SetTimeBeforeChapterStart(void*);
void PlaceBirdAtCoopSpawn(void*, s32);
void RequestChapterEndEvent(void*);
extern void* gAnimalActors;
extern void* gEventManager;
extern void* gSaveGame;
extern void* gClockAlias;

void PrepareChapterEnding(SceneController* controller) {
    s32& event = Field<s32>(gSaveGame, 0x11CC8);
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
    SetTimeBeforeChapterStart(gClockAlias);
    RequestChapterEndEvent(gEventManager);
}
}
