#ifdef AWL_HOST
#include "game/FrameEvents.h"
#include "game/ChoiceMenu.h"
#include "game/FacilityStorage.h"
#endif
#include "game/FacilityFlags.h"
#include "game/Virtual.h"
#include "game/Field.h"
#include "wlp0/states/MiniObjectFacility.h"

extern "C" {
#ifdef AWL_HOST
void SetFacilityAnimationRate(MiniObjectFacility*, f32);
void AwlOfferBookshelfOptions();

static inline void SetFacilitySpeed(MiniObjectFacility* self, f32 speed) {
    SetFacilityAnimationRate(self, speed);
}
#else
void GetRoomPieceFlag(FacilityFlagStorage*, PackedArray*, u32);

static inline void SetFacilitySpeed(MiniObjectFacility* self, f32 speed) {
    FacilityActor*& object = FACILITY_ACTOR(self);
    if (object != NULL) {
        SetRoomObjectAnimationRate(object, speed, 1);
        FacilityFlagStorage flag;
        GetRoomPieceFlag(&flag, &object->flags, FacilityActor::AdvanceAnimation);
        flag.Commit(1);
    }
}
#endif

extern void* gClockAlias;
extern void* gEventManager;
extern void* gDialogTask;
#ifndef AWL_HOST
extern u8* gSaveGame;
extern u8 choiceMenuStateHandlers[];
#endif

bool TryStartMatchingEvent(void*, s32, s32, s32);
#ifdef AWL_HOST
#include "game/DialoguePrompt.h"
#else
s32 TryOpenDialogueWindow(void*, s32, s32, s32, s32, s32, s32, s32);
#endif
void CloseDialogueWindow(void*);

static inline void EnterState(MiniObjectFacility* self, s32 state) {
    self->state = state;
    (self->*miniObjectFacilityTable[self->state].enter)();
}

static inline void CloseMenu(MiniObjectFacility* self) {
#ifdef AWL_HOST
    delete self->menu;
    self->menu = NULL;
#else
    delete Field<Polymorphic<0>*>(self, 0xD8);
    Field<Polymorphic<0>*>(self, 0xD8) = NULL;
#endif
}

static inline bool ChoiceReady(void* menu) {
#ifdef AWL_HOST
    return static_cast<const ChoiceMenu*>(menu)->IsIdle();
#else
    return Field<u8*>(menu, 0x34) == choiceMenuStateHandlers;
#endif
}

static inline void ReturnToFacility(MiniObjectFacility* self) {
    SetFacilitySpeed(self, 0.0f);
    EnterState(self, facilityInteractionConfigs[FACILITY_KIND(self)].initialState);
}

s32 FinishMiniTelevisionSession(MiniObjectFacility* self, StateEvent*) {
    SendFacilityInteractionComplete(self, 1);
#ifdef AWL_HOST
    gClock->running = true;
#else
    Field<u8>(gClockAlias, 8) = 1;
#endif
    ReturnToFacility(self);
    return 0;
}

s32 CloseMiniFacilityOptionsMenu(MiniObjectFacility* self, StateEvent*) {
    SendFacilityInteractionComplete(self, 1);
    ReturnToFacility(self);
    CloseMenu(self);
    return 0;
}

void BeginMiniSleepDialogue(MiniObjectFacility* self) {
    if (TryStartMatchingEvent(gEventManager, 5, 0, 0)) {
        ReturnToFacility(self);
    } else {
        TryOpenDialogueWindow(gDialogTask, 1, 0x33, 0x98, -1, 0x70, 0, 0);
    }
}

s32 HandleMiniItemWithdrawalChoice(MiniObjectFacility* self, StateEvent*) {
    if (FacilityDialogueBusy(gDialogTask)) {
        return 0;
    }
    if (FacilityAnswer(gDialogTask) == 0) {
        EnterState(self, self->state + 1);
        SendFacilityInteractionComplete(self, 1);
    } else {
        SendFacilityEvent(self, 1, 0x1B);
        ReturnToFacility(self);
    }
    return 0;
}

s32 ResolveMiniItemBoxSelection(MiniObjectFacility* self, StateEvent*) {
#ifdef AWL_HOST
    ChoiceMenu* menu = self->menu;
#else
    void* menu = Field<void*>(self, 0xD8);
#endif
    u8 done = ChoiceReady(menu);
    if (done == false) {
        return 0;
    }
    if (FacilityDialogueBusy(gDialogTask)) {
        CloseDialogueWindow(gDialogTask);
    } else {
#ifdef AWL_HOST
        self->item = menu->result;
#else
        FACILITY_ITEM(self) = Field<s32>(menu, 4);
#endif
        CloseMenu(self);
        if (FACILITY_ITEM(self) == -1) {
            SendFacilityEvent(self, 1, 0x1B);
            ReturnToFacility(self);
        } else {
            EnterState(self, self->state + 1);
        }
        return 0;
    }
    return 0;
}

static inline s32 GetFacilityItem(s32 selection) {
#ifdef AWL_HOST
    return FacilityBoxItem(selection);
#else
    typedef Method1<4, 0x24, s32, s32> Inventory;
    Inventory& inventory = Field<Inventory>(gSaveGame, 0x118C8);
    u32 i = 0;
    s32 count = 0;
    for (; i < 4; ++i) {
        if (inventory.Invoke(facilityItemBoxChoices[i]) && count++ == selection) {
            return facilityItemBoxChoices[i];
        }
    }
    return 0;
#endif
}

s32 WithdrawMiniItemBoxSelection(MiniObjectFacility* self, StateEvent*) {
    s32 item = GetFacilityItem(FACILITY_ITEM(self));
#ifdef AWL_HOST
    gSaveGame->collectionBox.Change(item, -1, -1);
#else
    typedef Method3<4, 0x30, void, s32, s32, s32> Inventory;
    Field<Inventory>(gSaveGame, 0x118C8).Invoke(item, -1, -1);
#endif
    SendFacilityItemReply(self, 1, item);
    ReturnToFacility(self);
    return 0;
}

s32 HandleMiniLivingMenuChoice(MiniObjectFacility* self, StateEvent*) {
#ifdef AWL_HOST
    ChoiceMenu* menu = self->menu;
#else
    void* menu = Field<void*>(self, 0xD8);
#endif
    u8 done = ChoiceReady(menu);
    if (done == false) {
        return 0;
    }

#ifdef AWL_HOST
    self->item = menu->result;
#else
    FACILITY_ITEM(self) = Field<s32>(menu, 4);
#endif
    CloseMenu(self);
    switch (FACILITY_ITEM(self)) {
    case -1:
        EnterState(self, self->state + 1);
        break;
    case 0:
        EnterState(self, 10);
        break;
    default:
        EnterState(self, 9);
        break;
    }
    return 0;
}

bool IsScheduleEventAvailable(void*);

s32 HandleMiniFacilityOption(MiniObjectFacility* self, StateEvent*) {
#ifdef AWL_HOST
    ChoiceMenu* menu = self->menu;
    if (facilityInteractionConfigs[self->kind].parameter == 0x99 &&
        menu->state == &choiceMenuStateHandlers[ChoiceState::Active]) {
        AwlOfferBookshelfOptions();
    }
#else
    void* menu = Field<void*>(self, 0xD8);
#endif
    u8 done = ChoiceReady(menu);
    if (done == false) {
        return 0;
    }

#ifdef AWL_HOST
    s32 choice = menu->result;
#else
    s32 choice = Field<s32>(menu, 4);
#endif
    if (choice == -1) {
        if (facilityInteractionConfigs[FACILITY_KIND(self)].parameter == 0x99) {
            FACILITY_ITEM(self) = 0x10000;
            EnterState(self, 12);
        } else {
            EnterState(self, 20);
        }
    } else {
        switch (PrepareFacilityDialogue(self, facilityInteractionConfigs[FACILITY_KIND(self)].parameter)) {
        case 0x99:
            EnterState(self, self->state + 1);
            break;
        case 0x9A:
            break;
        case 0x9B:
#ifdef AWL_HOST
            if (choice == 3 && IsScheduleEventAvailable(&gSaveGame->schedule)) {
#else
            if (choice == 3 && IsScheduleEventAvailable(gSaveGame + 0x29A08)) {
#endif
                EnterState(self, 22);
            } else {
                EnterState(self, 21);
            }
            break;
        }
    }
    return 0;
}
}
