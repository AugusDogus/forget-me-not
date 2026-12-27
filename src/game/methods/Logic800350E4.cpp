#include "game/ActorModel.h"
#include "game/Directions.h"
#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/MapWorld.h"
#include "game/RoomActors.h"
#include "game/Scene.h"
#include "game/ScreenEffect.h"
#include "game/State.h"

struct ItemEvent {
    s32 sender;
    s32 type;
    u32 parameter;
    s32 state;
    s32 item;
    s32 target;
    s32 index;
    s32 object;
    Vec position;
    f32 angle;

    ItemEvent(s32 itemId, s32 eventType, s32 senderId, u32 param)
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
s32 SetActorPosition(void*, Vec*);
s32 SendActorMessage(ItemEvent*);
u8 FindNearbyMapPlacement(MapWorld*, Vec*, s32, Vec, s32, s32, s32, s32, Vec, f32, f32, f32);
void RefreshPlayerHeldItemModel(void*);
void ChangePlayerState(void*, s32);
void AdjustItemPlacementForCamera(void*, s32, Vec*, const Vec*);
void PlayPlayerActionMotion(s32, s32, s32, s32, s32, s32);
void SetActorDisplayHeldItem(s32, s32);
void SetActorDisplayHeldModel(s32, s32);
void RelaxActorDisplayGaze(void*, f32);
void RefreshFieldCameraPlane(void*);
void AdjustFieldCameraForTerrain(void*);
s32 GetHorseId(void*);
s32 GetActorIdForAnimal(void*, s32);
void DisableFishingManager(void*);
void ClearFishingData(void*);
void ClearMotionChildAttachment(void*);
extern void* gFishingManager;
extern u8* gRuntimeState;
extern void* gAnimalActors;
extern void* gEventManager;
extern u8* gSaveGame;
extern SceneController* gSceneController;
extern void* gFieldView;
extern GXColor lbl_8034CC84;
extern GXColor lbl_8034A228;
}

static inline s32 PrimaryItem(void* items) {
    return Field<s32>(items, 0x144);
}

static inline s32 SecondaryItem(void* items) {
    return Field<s32>(items, 0x148);
}

static inline void ResetView() {
    Field<f32>(gFieldView, 0x30) = 12.0f;
    Vec offset = {0.0f, 1.5f, 0.0f};
    Field<Vec>(gFieldView, 0xC) = offset;
    RefreshFieldCameraPlane(gFieldView);
    AdjustFieldCameraForTerrain(gFieldView);
}

extern "C" {
void FinishPlayerAnimalCall(void* self, StateEvent*) {
    if (gScreenEffects->fade.IsFading()) {
        return;
    }
    if (Field<s32>(self, 0x64) == 1 &&
        gMapWorld->CameraRegion(Field<s32>(self, 0x64), &Field<Vec>(self, 0x4C)) == -1) {
        s32 target;
        if (Field<u8>(self, 0x14C8)) {
            if (Field<s32>(gSaveGame, 0x29A60) == 0x27) {
                target = 0x38;
            } else {
                target = 0x39;
            }
        } else {
            void* table = gAnimalActors;
            target = GetActorIdForAnimal(table, GetHorseId(gSaveGame + 0x27E60));
        }

        ItemLocation location;
        Vec point;

        enum { LinkedPosition = 2, StoredPosition = 3 };

        FindNearbyMapPlacement(gMapWorld, &point, Field<s32>(self, 0x64), Field<Vec>(self, 0x4C), 20, 4,
                    target == 0x38 ? LinkedPosition : StoredPosition, 0, unitZ, 3.0f, 10.0f, 0.5f);
        SetActorPosition(&Field<u8>(self, 0x30), &Field<Vec>(self, 0x4C));
        location.room = Field<s32>(self, 0x64);
        location.position = point;
        location.direction = unitZ;
        AdjustItemPlacementForCamera(self, location.room, &location.position, &location.direction);
        ItemEvent event(target, 0x22, Field<s32>(Field<void*>(self, 0x14), 4),
                        reinterpret_cast<u32>(&location));
        SendActorMessage(&event);
    }
    ResetView();
    gScreenEffects->fade.Start(lbl_8034A228, lbl_8034CC84, 0.2f, false, false);
    ChangePlayerState(self, 0);
}

void RestorePlayerAfterEvent(void* self, StateEvent*) {
    u8 ready = 0;
    if (Field<s32>(gEventManager, 0x680) == -1 && Field<s32>(gEventManager, 0x58C) == 0) {
        ready = 1;
    }
    if (!ready) {
        return;
    }

    if (Field<s32>(self, 0x1388) == 0x23 || Field<s32>(self, 0x1388) == 0x22 ||
        Field<s32>(self, 0x1388) == 0x21) {
        if (!Field<u8>(Field<void*>(self, 0x135C), 0x17D)) {
            return;
        }
        gClock->running = true;
    }
    RelaxActorDisplayGaze(Field<void*>(self, 0xBC), 1.0f);
    s32 state = Field<s32>(self, 0x1364);
    if ((state == 0xB || state == 0xE || state == 0xD4) &&
        SecondaryItem(Field<void*>(self, 0x135C)) != 0 && Field<s32>(self, 0x1388) != 2) {
        Field<ActorModel*>(gRuntimeState, 0x3EC)->Show();
    }

    Field<Vec*>(self, 0xD0) = &Field<Vec>(self, 0x4C);
    Field<Vec*>(self, 0xD4) = &Field<Vec>(self, 0x58);
    if (Field<s32>(self, 0x1364) == 0xF && Field<u8>(gRuntimeState, 0x3F1)) {
        ClearFishingData(gRuntimeState + 0x50);
    }
    if (Field<s32>(self, 0x1364) == 0xF && Field<u8>(gSaveGame, 0x14D35) &&
        Field<s32>(gSaveGame, 0x2A290) != 0x28) {
        u8* data = gSaveGame;
        gSceneController->Request(6, 0x28, false);
        Vec position = {-3.0f, 0.0f, -5.0f};
        ItemLocation location = {0x28, position, Field<Vec>(data, 0x29F84)};
        ItemEvent event(1, 0x1F, 0, reinterpret_cast<u32>(&location));
        SendActorMessage(&event);
    }
    if (gSceneController->currentMode == 1 && Field<u8>(gFishingManager, 0x90)) {
        DisableFishingManager(gFishingManager);
    }

    if (Field<u8>(gRuntimeState, 0x3F2)) {
        ChangePlayerState(self, 0x12);
    } else if (Field<u8>(gRuntimeState, 0x49)) {
        ChangePlayerState(self, 0xCE);
    } else if (roomActors->FirstMode7()) {
        SetActorDisplayHeldModel(Field<s32>(self, 0xBC), Field<s32>(gRuntimeState, 0x3EC));
        ChangePlayerState(self, 0xB0);
    } else {
        if (PrimaryItem(Field<void*>(self, 0x135C)) != 0) {
            RefreshPlayerHeldItemModel(self);
            SetActorDisplayHeldItem(Field<s32>(self, 0xBC), Field<s32>(self, 0x1454));
        } else if (SecondaryItem(Field<void*>(self, 0x135C)) != 0) {
            Field<ActorModel*>(gRuntimeState, 0x3EC)->Show();
            SetActorDisplayHeldModel(Field<s32>(self, 0xBC), Field<s32>(gRuntimeState, 0x3EC));
        } else {
            ClearMotionChildAttachment(Field<u8*>(self, 0xBC) + 0x54);
        }
        PlayPlayerActionMotion(Field<s32>(self, 0xBC), 1, Field<s32>(self, 0x138C),
                    PrimaryItem(Field<void*>(self, 0x135C)),
                    SecondaryItem(Field<void*>(self, 0x135C)), 4);
        ChangePlayerState(self, 0);
    }
}
}
