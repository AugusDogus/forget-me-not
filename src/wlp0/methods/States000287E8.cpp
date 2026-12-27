#include "game/Field.h"
#include "game/State.h"
#include "wlp0/states/MiniObjectFacility.h"
#include "game/Virtual.h"

#ifdef AWL_HOST
#include "game/QuantityMenu.h"
#include "game/RecordPlayer.h"
#include "game/SaveGame.h"
#endif

extern "C" {
#ifdef AWL_HOST
void StartEggIncubation(EggIncubator*);
bool IsQuantityMenuIdle(QuantityMenu*);
extern void* gDialogTask;
#else
void StartEggIncubation(s32);
s32 GetQuantityMenuValue(void*);
u8 IsQuantityMenuIdle(void*);
extern void* gDialogTask;
extern s32 gSaveGame;
extern void** gRecordPlayer;
#endif

s32 PollMiniSupplyQuantityPrompt(MiniObjectFacility* self) {
    if (FacilityDialogueBusy(gDialogTask)) {
        return 0;
    }
    ++self->state;
    (self->*miniObjectFacilityTable[self->state].enter)();
    return 0;
}

s32 PollMiniSupplyQuantity(MiniObjectFacility* self) {
#ifdef AWL_HOST
    if (!IsQuantityMenuIdle(self->quantity)) {
        return 0;
    }
    if (self->quantity->value <= 0) {
        delete self->quantity;
        self->quantity = NULL;
#else
    s32 value;
    void** value2;
    void** value3;

    if (IsQuantityMenuIdle(Field<void**>(self, 0xDC)) == 0) {
        return 0;
    }
    value2 = Field<void**>(self, 0xDC);
    if (value2 == NULL) {
        value = -1;
    } else {
        value = GetQuantityMenuValue(value2);
    }
    if (value <= 0) {
        value3 = Field<void**>(self, 0xDC);
        delete reinterpret_cast<Polymorphic<0x0>*>(value3);
        Field<void**>(self, 0xDC) = NULL;
#endif
        self->state = 0x45;
        (self->*miniObjectFacilityTable[self->state].enter)();
        return 0;
    }
    ++self->state;
    (self->*miniObjectFacilityTable[self->state].enter)();
    return 0;
}

s32 PollMiniSupplyCapacityWarning(MiniObjectFacility* self) {
#ifdef AWL_HOST
    if (FacilityDialogueBusy(gDialogTask)) {
        return 0;
    }
    delete self->menu;
    self->menu = NULL;
#else
    void** value;

    if (FacilityDialogueBusy(gDialogTask)) {
        return 0;
    }
    value = Field<void**>(self, 0xD8);
    delete reinterpret_cast<Polymorphic<0x0>*>(value);
    Field<void**>(self, 0xD8) = NULL;
#endif
    self->state = 0x4A;
    (self->*miniObjectFacilityTable[self->state].enter)();
    return 0;
}

s32 HandleMiniRecordPlayerEvent(MiniObjectFacility* self, StateEvent* event) {
    s32 value;
#ifndef AWL_HOST
    void* value2;
#endif

    value = event->kind;
    switch (value) {
    case 1:
        FACILITY_ITEM(self) = FacilityItem(event);
        self->state = 0x24;
        (self->*miniObjectFacilityTable[self->state].enter)();
        break;
    case 10:
        if (FacilityArgument(event) == 0) {
#ifdef AWL_HOST
            const RecordPlayerSelection* selection = gRecordPlayer->selection;
            if (selection->recordIndex == -1) {
#else
            value2 = *gRecordPlayer;
            if (Field<s32>(value2, 4) == -1) {
#endif
                FACILITY_MESSAGE(self) = 0xA7;
                self->state = 1;
                (self->*miniObjectFacilityTable[self->state].enter)();
#ifdef AWL_HOST
            } else if (!selection->enabled) {
#else
            } else if (Field<u8>(value2, 8) == 0) {
#endif
                self->state = 0x29;
                (self->*miniObjectFacilityTable[self->state].enter)();
            } else {
                self->state = 0x2A;
                (self->*miniObjectFacilityTable[self->state].enter)();
            }
        } else {
            FACILITY_MESSAGE(self) = 0x1CC;
            self->state = 1;
            (self->*miniObjectFacilityTable[self->state].enter)();
        }
        break;
    }
    return 0;
}

s32 HandleMiniFodderStorageEvent(MiniObjectFacility* self, StateEvent* event) {
    s32 value;
    s32 value2;

    value2 = 0;
    value = event->kind;
    switch (value) {
    case 10:
        self->state = 1;
        (self->*miniObjectFacilityTable[self->state].enter)();
        break;
    case 2:
        self->state = 0x34;
        (self->*miniObjectFacilityTable[self->state].enter)();
        break;
    case 3:
        self->state = 0x32;
        (self->*miniObjectFacilityTable[self->state].enter)();
        break;
    default:
        value2 = 3;
        break;
    }
    return value2;
}

s32 StartMiniEggIncubation(MiniObjectFacility* self, StateEvent* event) {
    if (event->kind != 0x1C) {
        return 3;
    }
#ifdef AWL_HOST
    StartEggIncubation(&gSaveGame->incubator);
#else
    StartEggIncubation(gSaveGame + 0x124B4);
#endif
    ++self->state;
    (self->*miniObjectFacilityTable[self->state].enter)();
    return 0;
}

s32 StartMiniFacilityQuarterTurn(MiniObjectFacility* self, StateEvent* event) {
    if (event->kind != 0x1C) {
        return 3;
    }
    FACILITY_ITEM(self) = FacilityArgument(event);
    ++self->state;
    (self->*miniObjectFacilityTable[self->state].enter)();
    return 0;
}

s32 AdvanceMiniFacilityOnCompletion(MiniObjectFacility* self, StateEvent* event) {
    if (event->kind != 0x1C) {
        return 3;
    }
    ++self->state;
    (self->*miniObjectFacilityTable[self->state].enter)();
    return 0;
}

s32 AdvanceMiniFacilityAfterItemAction(MiniObjectFacility* self, StateEvent* event) {
    if (event->kind != 0x1C) {
        return 3;
    }
    ++self->state;
    (self->*miniObjectFacilityTable[self->state].enter)();
    return 1;
}

s32 PollMiniFacilityTreeDialogue(MiniObjectFacility* self) {
    if (FacilityDialogueBusy(gDialogTask)) {
        return 0;
    }
    self->state = 8;
    (self->*miniObjectFacilityTable[self->state].enter)();
    return 0;
}
}
