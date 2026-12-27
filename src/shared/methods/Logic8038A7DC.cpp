#include "game/Field.h"
#include "game/Virtual.h"
#include "wlp0/states/MiniObjectFacility.h"

extern "C" {
extern u8* gSaveGame;

s32 HandleMiniStallFeedEvent(MiniObjectFacility* self, StateEvent* event) {
    Field<s32>(self, 0x108) = Field<s32>(event, 0xC);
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
        Field<Method3<4, 0x30, void, s32, s32, s32> >(gSaveGame, 0x118C8)
            .Invoke(Field<s32>(event, 0xC), 1, -1);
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
s32 TryOpenDialogueWindow(s32, s32, s32, s32, s32, s32, s32, s32);
extern const FacilityResource facilityMenuTree[];
extern s32 gDialogTask;

s32 OpenMiniFacilityTreeDialogue(void* self) {
    s32 id = PrepareFacilityDialogue(self, facilityMenuTree[Field<u32>(self, 0x108)].id);
    return TryOpenDialogueWindow(gDialogTask, 1, 0x33, id, -1, 0x70, 0, 0);
}
}
