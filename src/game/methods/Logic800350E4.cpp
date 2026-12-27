#include "game/ActorModel.h"
#include "game/Directions.h"
#include "game/PlayerFields.h"
#ifdef AWL_HOST
#include "game/EventInterpreter.h"
#include "game/FieldView.h"
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#include "sdk/world.h"
#endif
#include "game/FrameEvents.h"
#include "game/MapWorld.h"
#include "game/RoomActors.h"
#include "game/Scene.h"
#include "game/ScreenEffect.h"
#include "game/State.h"

struct ItemEvent {
    s32 sender;
    s32 type;
    uaddr parameter;
    s32 state;
    s32 item;
    s32 target;
    s32 index;
    s32 object;
    Vec position;
    f32 angle;

    ItemEvent(s32 itemId, s32 eventType, s32 senderId, uaddr param)
        : sender(senderId), type(eventType), parameter(param), state(0), item(itemId), target(-1),
          index(-1), object(0), position(origin), angle(0.0f) {}

    virtual ~ItemEvent() {}
};

struct ItemLocation {
    s32 room;
    Vec position;
    Vec direction;
    u8 reserved[4];
};

extern "C" {
#ifdef AWL_HOST
s32 SetActorPosition(ItemGroup59*, Vec*);
#else
s32 SetActorPosition(void*, Vec*);
#endif
s32 SendActorMessage(ItemEvent*);
u8 FindNearbyMapPlacement(MapWorld*, Vec*, s32, Vec, s32, s32, s32, s32, Vec, f32, f32, f32);
void RefreshPlayerHeldItemModel(void*);
void ChangePlayerState(void*, s32);
void AdjustItemPlacementForCamera(void*, s32, Vec*, const Vec*);
#ifdef AWL_HOST
void PlayPlayerActionMotion(ResidentSlot*, s32, s32, s32, s32, s32);
void SetActorDisplayHeldItem(ResidentSlot*, GplInstance*);
void SetActorDisplayHeldModel(ResidentSlot*, ActorModel*);
#else
void PlayPlayerActionMotion(s32, s32, s32, s32, s32, s32);
void SetActorDisplayHeldItem(s32, s32);
void SetActorDisplayHeldModel(s32, s32);
#endif
void RelaxActorDisplayGaze(void*, f32);
void RefreshFieldCameraPlane(void*);
void AdjustFieldCameraForTerrain(void*);
s32 GetHorseId(void*);
s32 GetActorIdForAnimal(void*, s32);
void DisableFishingManager(void*);
void ClearFishingData(void*);
void ClearMotionChildAttachment(void*);
extern void* gFishingManager;
#ifndef AWL_HOST
extern u8* gRuntimeState;
#endif
extern void* gAnimalActors;
#ifndef AWL_HOST
extern void* gEventManager;
extern u8* gSaveGame;
#endif
extern SceneController* gSceneController;
#ifndef AWL_HOST
extern void* gFieldView;
#endif
extern GXColor lbl_8034CC84;
extern GXColor lbl_8034A228;
}

#ifdef AWL_HOST
static inline s32 PrimaryItem(const PlayerStatus* items) {
    return items->item;
#else
static inline s32 PrimaryItem(void* items) {
    return Field<s32>(items, 0x144);
#endif
}

#ifdef AWL_HOST
static inline s32 SecondaryItem(const PlayerStatus* items) {
    return items->carried;
#else
static inline s32 SecondaryItem(void* items) {
    return Field<s32>(items, 0x148);
#endif
}

static inline void ResetView() {
#ifdef AWL_HOST
    gFieldView->settings.distance = 12.0f;
#else
    Field<f32>(gFieldView, 0x30) = 12.0f;
#endif
    Vec offset = {0.0f, 1.5f, 0.0f};
#ifdef AWL_HOST
    gFieldView->settings.target = offset;
#else
    Field<Vec>(gFieldView, 0xC) = offset;
#endif
    RefreshFieldCameraPlane(gFieldView);
    AdjustFieldCameraForTerrain(gFieldView);
}

extern "C" {
void FinishPlayerAnimalCall(void* self, StateEvent*) {
    if (gScreenEffects->fade.IsFading()) {
        return;
    }
    if (PLAYER_FIELD(self, room, s32, 0x64) == 1 &&
        gMapWorld->CameraRegion(PLAYER_FIELD(self, room, s32, 0x64), &PLAYER_FIELD(self, position, Vec, 0x4C)) == -1) {
        s32 target;
        if (PLAYER_FIELD(self, callPending, u8, 0x14C8)) {
#ifdef AWL_HOST
            if (gSaveGame->dogId == 0x27) {
#else
            if (Field<s32>(gSaveGame, 0x29A60) == 0x27) {
#endif
                target = 0x38;
            } else {
                target = 0x39;
            }
        } else {
            void* table = gAnimalActors;
#ifdef AWL_HOST
            target = GetActorIdForAnimal(table, GetHorseId(&gSaveGame->animals));
#else
            target = GetActorIdForAnimal(table, GetHorseId(gSaveGame + 0x27E60));
#endif
        }

        ItemLocation location;
        Vec point;

        enum { LinkedPosition = 2, StoredPosition = 3 };

        FindNearbyMapPlacement(gMapWorld, &point, PLAYER_FIELD(self, room, s32, 0x64), PLAYER_FIELD(self, position, Vec, 0x4C), 20, 4,
                    target == 0x38 ? LinkedPosition : StoredPosition, 0, unitZ, 3.0f, 10.0f, 0.5f);
#ifdef AWL_HOST
        SetActorPosition(&Player(self), &Player(self).position);
#else
        SetActorPosition(&Field<u8>(self, 0x30), &PLAYER_FIELD(self, position, Vec, 0x4C));
#endif
        location.room = PLAYER_FIELD(self, room, s32, 0x64);
        location.position = point;
        location.direction = unitZ;
        AdjustItemPlacementForCamera(self, location.room, &location.position, &location.direction);
#ifdef AWL_HOST
        ItemEvent event(target, 0x22, Player(self).id,
#else
        ItemEvent event(target, 0x22, Field<s32>(Field<void*>(self, 0x14), 4),
#endif
                        reinterpret_cast<uaddr>(&location));
        SendActorMessage(&event);
    }
    ResetView();
    gScreenEffects->fade.Start(lbl_8034A228, lbl_8034CC84, 0.2f, false, false);
    ChangePlayerState(self, 0);
}

void RestorePlayerAfterEvent(void* self, StateEvent*) {
#ifdef AWL_HOST
    if (!gEventManager->script.Idle()) {
#else
    u8 ready = 0;
    if (Field<s32>(gEventManager, 0x680) == -1 && Field<s32>(gEventManager, 0x58C) == 0) {
        ready = 1;
    }
    if (!ready) {
#endif
        return;
    }

    if (PLAYER_FIELD(self, target, s32, 0x1388) == 0x23 || PLAYER_FIELD(self, target, s32, 0x1388) == 0x22 ||
        PLAYER_FIELD(self, target, s32, 0x1388) == 0x21) {
#ifdef AWL_HOST
        if (!Player(self).status->flag17D) {
#else
        if (!Field<u8>(PLAYER_FIELD(self, status, void*, 0x135C), 0x17D)) {
#endif
            return;
        }
        gClock->running = true;
    }
    RelaxActorDisplayGaze(PLAYER_FIELD(self, display, void*, 0xBC), 1.0f);
    s32 state = PLAYER_FIELD(self, state, s32, 0x1364);
    if ((state == 0xB || state == 0xE || state == 0xD4) &&
        SecondaryItem(PLAYER_FIELD(self, status, void*, 0x135C)) != 0 && PLAYER_FIELD(self, target, s32, 0x1388) != 2) {
#ifdef AWL_HOST
        gRuntimeState->carriedModel->Show();
#else
        Field<ActorModel*>(gRuntimeState, 0x3EC)->Show();
#endif
    }

    PLAYER_FIELD(self, motion.position, Vec*, 0xD0) = &PLAYER_FIELD(self, position, Vec, 0x4C);
    PLAYER_FIELD(self, motion.direction, Vec*, 0xD4) = &PLAYER_FIELD(self, direction, Vec, 0x58);
#ifdef AWL_HOST
    if (PLAYER_FIELD(self, state, s32, 0x1364) == 0xF && gRuntimeState->field3F1) {
        ClearFishingData(&gRuntimeState->resource);
#else
    if (PLAYER_FIELD(self, state, s32, 0x1364) == 0xF && Field<u8>(gRuntimeState, 0x3F1)) {
        ClearFishingData(gRuntimeState + 0x50);
#endif
    }
#ifdef AWL_HOST
    if (PLAYER_FIELD(self, state, s32, 0x1364) == 0xF && gSaveGame->report.active &&
        gSaveGame->rooms[0] != 0x28) {
        SaveGame* data = gSaveGame;
#else
    if (PLAYER_FIELD(self, state, s32, 0x1364) == 0xF && Field<u8>(gSaveGame, 0x14D35) &&
        Field<s32>(gSaveGame, 0x2A290) != 0x28) {
        u8* data = gSaveGame;
#endif
        gSceneController->Request(6, 0x28, false);
        Vec position = {-3.0f, 0.0f, -5.0f};
#ifdef AWL_HOST
        ItemLocation location = {0x28, position, data->directions[0]};
#else
        ItemLocation location = {0x28, position, Field<Vec>(data, 0x29F84)};
#endif
        ItemEvent event(1, 0x1F, 0, reinterpret_cast<uaddr>(&location));
        SendActorMessage(&event);
    }
#ifdef AWL_HOST
    if (gSceneController->currentMode == 1 && AwlFishingManagerEnabled()) {
#else
    if (gSceneController->currentMode == 1 && Field<u8>(gFishingManager, 0x90)) {
#endif
        DisableFishingManager(gFishingManager);
    }

#ifdef AWL_HOST
    if (gRuntimeState->field3F2) {
#else
    if (Field<u8>(gRuntimeState, 0x3F2)) {
#endif
        ChangePlayerState(self, 0x12);
#ifdef AWL_HOST
    } else if (gRuntimeState->field49) {
#else
    } else if (Field<u8>(gRuntimeState, 0x49)) {
#endif
        ChangePlayerState(self, 0xCE);
    } else if (roomActors->FirstMode7()) {
#ifdef AWL_HOST
        SetActorDisplayHeldModel(PLAYER_FIELD(self, display, s32, 0xBC), gRuntimeState->carriedModel);
#else
        SetActorDisplayHeldModel(PLAYER_FIELD(self, display, s32, 0xBC), Field<s32>(gRuntimeState, 0x3EC));
#endif
        ChangePlayerState(self, 0xB0);
    } else {
        if (PrimaryItem(PLAYER_FIELD(self, status, void*, 0x135C)) != 0) {
            RefreshPlayerHeldItemModel(self);
            SetActorDisplayHeldItem(PLAYER_FIELD(self, display, s32, 0xBC), PLAYER_FIELD(self, primary, s32, 0x1454));
        } else if (SecondaryItem(PLAYER_FIELD(self, status, void*, 0x135C)) != 0) {
#ifdef AWL_HOST
            gRuntimeState->carriedModel->Show();
            SetActorDisplayHeldModel(PLAYER_FIELD(self, display, s32, 0xBC), gRuntimeState->carriedModel);
#else
            Field<ActorModel*>(gRuntimeState, 0x3EC)->Show();
            SetActorDisplayHeldModel(PLAYER_FIELD(self, display, s32, 0xBC), Field<s32>(gRuntimeState, 0x3EC));
#endif
        } else {
            ClearMotionChildAttachment(PLAYER_PLAYBACK(self));
        }
        PlayPlayerActionMotion(PLAYER_FIELD(self, display, s32, 0xBC), 1, PLAYER_FIELD(self, targetId.kind, s32, 0x138C),
                    PrimaryItem(PLAYER_FIELD(self, status, void*, 0x135C)),
                    SecondaryItem(PLAYER_FIELD(self, status, void*, 0x135C)), 4);
        ChangePlayerState(self, 0);
    }
}
}
