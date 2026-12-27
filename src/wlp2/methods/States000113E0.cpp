#include "game/FacilityFlags.h"
#include "game/Field.h"
#include "game/State.h"
#include "wlp2/states/RoomObjectFacility.h"
#include "game/Virtual.h"

struct TrackSelection {
    u32 field00;
    s32 index;
    bool enabled;
};

struct RecordPlayer {
    TrackSelection* selection;
    u16 archive;
    u8* buffer;
};

struct SceneController;
struct ScreenFade;

struct QuantityMenu {
    virtual ~QuantityMenu();
};

extern "C" {
void SendRoomFacilityEvent(void*, s32, s32);
s32 StartEggIncubation(u8*);
s32 GetQuantityMenuValue(const QuantityMenu*);
bool IsQuantityMenuIdle(const QuantityMenu*);
void RequestSceneChange(SceneController*, int, bool);
void StartScreenFadeToColor(ScreenFade*, const u32*, f32, bool, bool);
bool IsScreenFading(const ScreenFade*);
extern const FacilityConfig lbl_3_rodata_175C[];
extern u32 lbl_3_rodata_1904;
extern ScreenFade* gScreenEffectsAlias;
extern void* gDialogTask;
extern u8* gSaveGame;
extern RecordPlayer* gRecordPlayer;
extern SceneController* gSceneController;

s32 EndRoomFacilityUpdate(RoomObjectFacility* self, StateEvent* event) {
    return (self->*roomObjectFacilityTable[self->state].handlers[2])(event);
}

s32 HandleRoomFacilityEvent(RoomObjectFacility* self, StateEvent* event) {
    return (self->*roomObjectFacilityTable[self->state].handlers[4])(event);
}

s32 AdvanceRoomFacilityDialogue(RoomObjectFacility* self) {
    if (Field<s32>(gDialogTask, 0x48) != 0) {
        return 0;
    }
    ++self->state;
    (self->*roomObjectFacilityTable[self->state].enter)();
    return 0;
}

static inline u8 IsReady(FacilityActor* actor) {
    if (actor == NULL) {
        return 0;
    }
    return actor->finished;
}

s32 DispatchRoomFacilityAfterAnimation(RoomObjectFacility* self) {
    if (IsReady(Field<FacilityActor*>(self, 0xFC))) {
        const FacilityConfig* config = &lbl_3_rodata_175C[Field<s32>(self, 0xD0)];
        switch (config->kind) {
        case 1:
            self->state = 6;
            (self->*roomObjectFacilityTable[self->state].enter)();
            break;
        case 2:
            RequestSceneChange(gSceneController, config->parameter, false);
            break;
        case 3:
            self->state = 0x12;
            (self->*roomObjectFacilityTable[self->state].enter)();
            break;
        case 0:
            self->state = 1;
            (self->*roomObjectFacilityTable[self->state].enter)();
            break;
        }
    }
    return 0;
}

s32 AdvanceRoomSleepDialogue(RoomObjectFacility* self) {
    if (Field<s32>(gDialogTask, 0x48) != 0) {
        return 0;
    }
    ++self->state;
    (self->*roomObjectFacilityTable[self->state].enter)();
    return 0;
}

s32 AwaitRoomTelevisionEntryFade(RoomObjectFacility* self) {
    if (!IsScreenFading(gScreenEffectsAlias)) {
        ++self->state;
        (self->*roomObjectFacilityTable[self->state].enter)();
    }
    return 0;
}

s32 ReleaseRoomTelevisionTasks(RoomObjectFacility* self) {
    if (!IsScreenFading(gScreenEffectsAlias)) {
        Polymorphic<0x10>*& television = Field<Polymorphic<0x10>*>(self, 0xD8);
        delete television;
        television = NULL;
        Polymorphic<0x10>*& view = Field<Polymorphic<0x10>*>(self, 0xDC);
        delete view;
        view = NULL;
        u32 to = lbl_3_rodata_1904;
        StartScreenFadeToColor(gScreenEffectsAlias, &to, 0.25f, false, false);
        ++self->state;
        (self->*roomObjectFacilityTable[self->state].enter)();
    }
    return 0;
}

s32 FinishRoomChildScheduleMessage(RoomObjectFacility* self) {
    if (Field<s32>(gDialogTask, 0x48) != 0) {
        return 0;
    }
    self->state = 0x12;
    (self->*roomObjectFacilityTable[self->state].enter)();
    return 0;
}

s32 HandleRoomScheduleEventReply(RoomObjectFacility* self) {
    if (Field<s32>(gDialogTask, 0x48) != 0) {
        return 0;
    }
    switch (Field<s32>(gDialogTask, 0x1C0)) {
    case 0:
        ++self->state;
        (self->*roomObjectFacilityTable[self->state].enter)();
        break;
    default:
    case 1:
        self->state = 0x12;
        (self->*roomObjectFacilityTable[self->state].enter)();
        break;
    }
    return 0;
}

s32 FinishRoomScheduleEventMessage(RoomObjectFacility* self) {
    if (Field<s32>(gDialogTask, 0x48) != 0) {
        return 0;
    }
    self->state = 0x12;
    (self->*roomObjectFacilityTable[self->state].enter)();
    return 0;
}

s32 ResetRoomItemBoxState(RoomObjectFacility* self) {
    self->state = 0x18;
    (self->*roomObjectFacilityTable[self->state].enter)();
    return 0;
}

s32 WaitForRoomItemBoxDialogue(RoomObjectFacility* self) {
    if (Field<s32>(gDialogTask, 0x48) != 0) {
        return 0;
    }
    ++self->state;
    (self->*roomObjectFacilityTable[self->state].enter)();
    return 0;
}

s32 RequestRoomRecordReturn(RoomObjectFacility* self) {
    SendRoomFacilityEvent(self, 1, 3);
    ++self->state;
    (self->*roomObjectFacilityTable[self->state].enter)();
    return 0;
}

s32 WaitForRoomIncubationMessage(RoomObjectFacility* self) {
    if (Field<s32>(gDialogTask, 0x48) != 0) {
        return 0;
    }
    ++self->state;
    (self->*roomObjectFacilityTable[self->state].enter)();
    return 0;
}

s32 PollRoomSupplyQuantityPrompt(RoomObjectFacility* self) {
    if (Field<s32>(gDialogTask, 0x48) != 0) {
        return 0;
    }
    ++self->state;
    (self->*roomObjectFacilityTable[self->state].enter)();
    return 0;
}

s32 PollRoomSupplyQuantity(RoomObjectFacility* self) {
    if (!IsQuantityMenuIdle(Field<QuantityMenu*>(self, 0xDC))) {
        return 0;
    }
    QuantityMenu* menu = Field<QuantityMenu*>(self, 0xDC);
    s32 quantity = menu == NULL ? -1 : GetQuantityMenuValue(menu);
    if (quantity <= 0) {
        delete Field<QuantityMenu*>(self, 0xDC);
        Field<QuantityMenu*>(self, 0xDC) = NULL;
        self->state = 0x45;
        (self->*roomObjectFacilityTable[self->state].enter)();
        return 0;
    }
    ++self->state;
    (self->*roomObjectFacilityTable[self->state].enter)();
    return 0;
}

s32 PollRoomSupplyCapacityWarning(RoomObjectFacility* self) {
    if (Field<s32>(gDialogTask, 0x48) != 0) {
        return 0;
    }
    delete Field<SupplyMenu*>(self, 0xD8);
    Field<SupplyMenu*>(self, 0xD8) = NULL;
    self->state = 0x4A;
    (self->*roomObjectFacilityTable[self->state].enter)();
    return 0;
}

s32 HandleRoomRecordPlayerEvent(RoomObjectFacility* self, StateEvent* event) {
    switch (event->kind) {
    case 1:
        Field<s32>(self, 0x108) = Field<s32>(event, 0xC);
        self->state = 0x24;
        (self->*roomObjectFacilityTable[self->state].enter)();
        break;
    case 10:
        if (Field<s32>(event, 8) == 0) {
            TrackSelection* selection = gRecordPlayer->selection;
            if (selection->index == -1) {
                Field<s32>(self, 0x104) = 0xA7;
                self->state = 1;
                (self->*roomObjectFacilityTable[self->state].enter)();
            } else if (!selection->enabled) {
                self->state = 0x29;
                (self->*roomObjectFacilityTable[self->state].enter)();
            } else {
                self->state = 0x2A;
                (self->*roomObjectFacilityTable[self->state].enter)();
            }
        } else {
            Field<s32>(self, 0x104) = 0x1CC;
            self->state = 1;
            (self->*roomObjectFacilityTable[self->state].enter)();
        }
        break;
    }
    return 0;
}

s32 HandleRoomFodderStorageEvent(RoomObjectFacility* self, StateEvent* event) {
    s32 result = 0;
    switch (event->kind) {
    case 10:
        self->state = 1;
        (self->*roomObjectFacilityTable[self->state].enter)();
        break;
    case 2:
        self->state = 0x34;
        (self->*roomObjectFacilityTable[self->state].enter)();
        break;
    case 3:
        self->state = 0x32;
        (self->*roomObjectFacilityTable[self->state].enter)();
        break;
    default:
        result = 3;
        break;
    }
    return result;
}

s32 StartRoomEggIncubation(RoomObjectFacility* self, StateEvent* event) {
    if (event->kind != 0x1C) {
        return 3;
    }
    StartEggIncubation(gSaveGame + 0x124B4);
    ++self->state;
    (self->*roomObjectFacilityTable[self->state].enter)();
    return 0;
}
}
