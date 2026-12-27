#include "game/FacilityFlags.h"
#include "game/Virtual.h"
#include "game/Field.h"
#include "wlp0/states/MiniObjectFacility.h"

extern "C" {
void GetRoomPieceFlag(FacilityFlagStorage*, PackedArray*, u32);

static inline void SetFacilitySpeed(MiniObjectFacility* self, f32 speed) {
    FacilityActor*& object = Field<FacilityActor*>(self, 0xFC);
    if (object != NULL) {
        SetRoomObjectAnimationRate(object, speed, 1);
        FacilityFlagStorage flag;
        GetRoomPieceFlag(&flag, &object->flags, FacilityActor::AdvanceAnimation);
        flag.Commit(1);
    }
}

extern void* gClockAlias;
extern void* gEventManager;
extern void* gDialogTask;
extern u8* gSaveGame;
extern u8 choiceMenuStateHandlers[];

bool TryStartMatchingEvent(void*, s32, s32, s32);
s32 TryOpenDialogueWindow(void*, s32, s32, s32, s32, s32, s32, s32);
void CloseDialogueWindow(void*);

static inline void EnterState(MiniObjectFacility* self, s32 state) {
    self->state = state;
    (self->*miniObjectFacilityTable[self->state].enter)();
}

static inline void CloseMenu(MiniObjectFacility* self) {
    delete Field<Polymorphic<0>*>(self, 0xD8);
    Field<Polymorphic<0>*>(self, 0xD8) = NULL;
}

static inline bool ChoiceReady(void* menu) {
    return Field<u8*>(menu, 0x34) == choiceMenuStateHandlers;
}

static inline void ReturnToFacility(MiniObjectFacility* self) {
    SetFacilitySpeed(self, 0.0f);
    EnterState(self, facilityInteractionConfigs[Field<s32>(self, 0xD0)].initialState);
}

s32 FinishMiniTelevisionSession(MiniObjectFacility* self, StateEvent*) {
    SendFacilityInteractionComplete(self, 1);
    Field<u8>(gClockAlias, 8) = 1;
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
    if (Field<s32>(gDialogTask, 0x48) != 0) {
        return 0;
    }
    if (Field<s32>(gDialogTask, 0x1C0) == 0) {
        EnterState(self, self->state + 1);
        SendFacilityInteractionComplete(self, 1);
    } else {
        SendFacilityEvent(self, 1, 0x1B);
        ReturnToFacility(self);
    }
    return 0;
}

s32 ResolveMiniItemBoxSelection(MiniObjectFacility* self, StateEvent*) {
    void* menu = Field<void*>(self, 0xD8);
    u8 done = ChoiceReady(menu);
    if (done == false) {
        return 0;
    }
    if (Field<s32>(gDialogTask, 0x48) != 0) {
        CloseDialogueWindow(gDialogTask);
    } else {
        Field<s32>(self, 0x108) = Field<s32>(menu, 4);
        CloseMenu(self);
        if (Field<s32>(self, 0x108) == -1) {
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
}

s32 WithdrawMiniItemBoxSelection(MiniObjectFacility* self, StateEvent*) {
    s32 item = GetFacilityItem(Field<s32>(self, 0x108));
    typedef Method3<4, 0x30, void, s32, s32, s32> Inventory;
    Field<Inventory>(gSaveGame, 0x118C8).Invoke(item, -1, -1);
    SendFacilityItemReply(self, 1, item);
    ReturnToFacility(self);
    return 0;
}

s32 HandleMiniLivingMenuChoice(MiniObjectFacility* self, StateEvent*) {
    void* menu = Field<void*>(self, 0xD8);
    u8 done = ChoiceReady(menu);
    if (done == false) {
        return 0;
    }

    Field<s32>(self, 0x108) = Field<s32>(menu, 4);
    CloseMenu(self);
    switch (Field<s32>(self, 0x108)) {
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
    void* menu = Field<void*>(self, 0xD8);
    u8 done = ChoiceReady(menu);
    if (done == false) {
        return 0;
    }

    s32 choice = Field<s32>(menu, 4);
    if (choice == -1) {
        if (facilityInteractionConfigs[Field<s32>(self, 0xD0)].parameter == 0x99) {
            Field<s32>(self, 0x108) = 0x10000;
            EnterState(self, 12);
        } else {
            EnterState(self, 20);
        }
    } else {
        switch (PrepareFacilityDialogue(self, facilityInteractionConfigs[Field<s32>(self, 0xD0)].parameter)) {
        case 0x99:
            EnterState(self, self->state + 1);
            break;
        case 0x9A:
            break;
        case 0x9B:
            if (choice == 3 && IsScheduleEventAvailable(gSaveGame + 0x29A08)) {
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
