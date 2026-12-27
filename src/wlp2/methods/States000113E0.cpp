#include "game/FacilityFlags.h"
#include "game/Field.h"
#include "game/State.h"
#include "wlp2/states/RoomObjectFacility.h"
#include "game/Virtual.h"

#ifdef AWL_HOST
#include "game/QuantityMenu.h"
#include "game/RecordPlayer.h"
#include "game/SaveGame.h"
#include "game/ScreenEffect.h"
struct SceneController;
struct ScreenFade;
#else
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
#endif

extern "C" {
#ifdef AWL_HOST
void AwlReleaseTelevisionTasks(void* self);
#endif
void SendRoomFacilityEvent(void*, s32, s32);
#ifdef AWL_HOST
void StartEggIncubation(EggIncubator*);
#else
s32 StartEggIncubation(u8*);
#endif
s32 GetQuantityMenuValue(const QuantityMenu*);
bool IsQuantityMenuIdle(const QuantityMenu*);
void RequestSceneChange(SceneController*, int, bool);
#ifdef AWL_HOST
extern const GXColor facilityFadeTo;
#else
void StartScreenFadeToColor(ScreenFade*, const u32*, f32, bool, bool);
extern u32 lbl_3_rodata_1904;
#endif
bool IsScreenFading(const ScreenFade*);
extern const FacilityConfig lbl_3_rodata_175C[];
extern ScreenFade* gScreenEffectsAlias;
extern void* gDialogTask;
#ifndef AWL_HOST
extern u8* gSaveGame;
extern RecordPlayer* gRecordPlayer;
#endif
extern SceneController* gSceneController;

s32 EndRoomFacilityUpdate(RoomObjectFacility* self, StateEvent* event) {
    return (self->*roomObjectFacilityTable[self->state].handlers[2])(event);
}

s32 HandleRoomFacilityEvent(RoomObjectFacility* self, StateEvent* event) {
    return (self->*roomObjectFacilityTable[self->state].handlers[4])(event);
}

s32 AdvanceRoomFacilityDialogue(RoomObjectFacility* self) {
    if (FacilityDialogueBusy(gDialogTask)) {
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
    if (IsReady(FACILITY_ACTOR(self))) {
        const FacilityConfig* config = &lbl_3_rodata_175C[FACILITY_KIND(self)];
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
    if (FacilityDialogueBusy(gDialogTask)) {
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
#ifdef AWL_HOST
        AwlReleaseTelevisionTasks(self);
        gScreenEffects->fade.Start(facilityFadeTo, 0.25f, false, false);
#else
        Polymorphic<0x10>*& television = Field<Polymorphic<0x10>*>(self, 0xD8);
        delete television;
        television = NULL;
        Polymorphic<0x10>*& view = Field<Polymorphic<0x10>*>(self, 0xDC);
        delete view;
        view = NULL;
        u32 to = lbl_3_rodata_1904;
        StartScreenFadeToColor(gScreenEffectsAlias, &to, 0.25f, false, false);
#endif
        ++self->state;
        (self->*roomObjectFacilityTable[self->state].enter)();
    }
    return 0;
}

s32 FinishRoomChildScheduleMessage(RoomObjectFacility* self) {
    if (FacilityDialogueBusy(gDialogTask)) {
        return 0;
    }
    self->state = 0x12;
    (self->*roomObjectFacilityTable[self->state].enter)();
    return 0;
}

s32 HandleRoomScheduleEventReply(RoomObjectFacility* self) {
    if (FacilityDialogueBusy(gDialogTask)) {
        return 0;
    }
    switch (FacilityAnswer(gDialogTask)) {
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
    if (FacilityDialogueBusy(gDialogTask)) {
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
    if (FacilityDialogueBusy(gDialogTask)) {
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
    if (FacilityDialogueBusy(gDialogTask)) {
        return 0;
    }
    ++self->state;
    (self->*roomObjectFacilityTable[self->state].enter)();
    return 0;
}

s32 PollRoomSupplyQuantityPrompt(RoomObjectFacility* self) {
    if (FacilityDialogueBusy(gDialogTask)) {
        return 0;
    }
    ++self->state;
    (self->*roomObjectFacilityTable[self->state].enter)();
    return 0;
}

s32 PollRoomSupplyQuantity(RoomObjectFacility* self) {
    if (!IsQuantityMenuIdle(FACILITY_QUANTITY(self))) {
        return 0;
    }
    QuantityMenu* menu = FACILITY_QUANTITY(self);
    s32 quantity = menu == NULL ? -1 : GetQuantityMenuValue(menu);
    if (quantity <= 0) {
        delete FACILITY_QUANTITY(self);
        FACILITY_QUANTITY(self) = NULL;
        self->state = 0x45;
        (self->*roomObjectFacilityTable[self->state].enter)();
        return 0;
    }
    ++self->state;
    (self->*roomObjectFacilityTable[self->state].enter)();
    return 0;
}

s32 PollRoomSupplyCapacityWarning(RoomObjectFacility* self) {
    if (FacilityDialogueBusy(gDialogTask)) {
        return 0;
    }
#ifdef AWL_HOST
    delete self->menu;
    self->menu = NULL;
#else
    delete Field<SupplyMenu*>(self, 0xD8);
    Field<SupplyMenu*>(self, 0xD8) = NULL;
#endif
    self->state = 0x4A;
    (self->*roomObjectFacilityTable[self->state].enter)();
    return 0;
}

s32 HandleRoomRecordPlayerEvent(RoomObjectFacility* self, StateEvent* event) {
    switch (event->kind) {
    case 1:
        FACILITY_ITEM(self) = FacilityItem(event);
        self->state = 0x24;
        (self->*roomObjectFacilityTable[self->state].enter)();
        break;
    case 10:
        if (FacilityArgument(event) == 0) {
#ifdef AWL_HOST
            RecordPlayerSelection* selection = gRecordPlayer->selection;
            if (selection->recordIndex == -1) {
#else
            TrackSelection* selection = gRecordPlayer->selection;
            if (selection->index == -1) {
#endif
                FACILITY_MESSAGE(self) = 0xA7;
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
            FACILITY_MESSAGE(self) = 0x1CC;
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
#ifdef AWL_HOST
    StartEggIncubation(&gSaveGame->incubator);
#else
    StartEggIncubation(gSaveGame + 0x124B4);
#endif
    ++self->state;
    (self->*roomObjectFacilityTable[self->state].enter)();
    return 0;
}
}
