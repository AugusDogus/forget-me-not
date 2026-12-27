#ifdef AWL_HOST
#include "game/FacilityStorage.h"
#endif
#include "game/Field.h"
#include "game/Virtual.h"
#include "wlp0/states/MiniObjectFacility.h"

extern "C" {
#ifndef AWL_HOST
extern u8* gSaveGame;
#endif

s32 HandleMiniStallFeedEvent(MiniObjectFacility* self, StateEvent* event) {
    FACILITY_ITEM(self) = FacilityItem(event);
    switch (event->kind) {
    case 10:
        self->state = 1;
        (self->*miniObjectFacilityTable[self->state].enter)();
        break;
    case 2:
        self->state = 0x42;
        (self->*miniObjectFacilityTable[self->state].enter)();
        break;
    case 0x15:
        self->state = 0x43;
        (self->*miniObjectFacilityTable[self->state].enter)();
        break;
    default:
        return 3;
    }
    return 0;
}

s32 HandleMiniObjectBoxEvent(MiniObjectFacility* self, StateEvent* event) {
    s32 result = 0;
    switch (event->kind) {
    case 10:
        self->state = 0x20;
        (self->*miniObjectFacilityTable[self->state].enter)();
        break;
    case 2:
#ifdef AWL_HOST
        gSaveGame->collectionBox.Change(FacilityItem(event), 1, -1);
#else
        Field<Method3<4, 0x30, void, s32, s32, s32> >(gSaveGame, 0x118C8)
            .Invoke(FacilityItem(event), 1, -1);
#endif
        self->state = 0x19;
        (self->*miniObjectFacilityTable[self->state].enter)();
        break;
    case 3:
        self->state = 0x1B;
        (self->*miniObjectFacilityTable[self->state].enter)();
        break;
    default:
        result = 3;
        break;
    }
    return result;
}
}

struct FacilityResource {
    u16 group;
    u16 id;
};

extern "C" {
s32 PrepareFacilityDialogue(void*, s32);
#ifdef AWL_HOST
#include "game/DialoguePrompt.h"
#else
s32 TryOpenDialogueWindow(s32, s32, s32, s32, s32, s32, s32, s32);
#endif
extern const FacilityResource facilityMenuTree[];
#ifdef AWL_HOST
extern void* gDialogTask;
#else
extern s32 gDialogTask;
#endif

#ifdef AWL_HOST
s32 OpenMiniFacilityTreeDialogue(MiniObjectFacility* self) {
#else
s32 OpenMiniFacilityTreeDialogue(void* self) {
#endif
    s32 id = PrepareFacilityDialogue(self, facilityMenuTree[FACILITY_SELECTION(self)].id);
    return TryOpenDialogueWindow(gDialogTask, 1, 0x33, id, -1, 0x70, 0, 0);
}
}
