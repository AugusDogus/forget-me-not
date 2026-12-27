#include "game/DisplayObject.h"
#include "game/Field.h"
#include "game/Item.h"
#include "game/FrameEvents.h"
#include "game/Memory.h"
#include "game/RoomActors.h"
#include "game/ScreenEffect.h"
#include "game/Virtual.h"
#include "game/Camera.h"

extern "C" {
void SetItemSymbolModel(const ItemInfo**, GplInstance**);
void SetItemDisplayModel(const ItemInfo**, GplInstance**);

void RefreshPlayerHeldItemModel(void* self) {
    s32 id = Field<s32>(Field<void*>(self, 0x135C), 0x144);
    if (id == NoItem) {
        Field<GplInstance*>(self, 0x1454)->Initialize();
        return;
    }

    const ItemInfo* item = itemTable;
    item += id;
    u8 category = item->category;
    if (int(category) == 1 || int(category) == 2 || int(category) == 4 || id == 0x4FF) {
        SetItemDisplayModel(&item, &Field<GplInstance*>(self, 0x1454));
    } else {
        SetItemSymbolModel(&item, &Field<GplInstance*>(self, 0x1454));
    }
}

s32 SelectPlayerActionMotion(void*, s32, s32, s32, s32, s32, s32);
void StopPlayerMovement(u8*, u8);
void ChangePlayerState(void*, s32);
void SetPlayerActionMaskForCarriedActor(void*, s32, s32);
void SetChildInfluenceFromTargetIdAndItem(void*, s32, s32);
void AwardPlayerActionSkillPoints(void*, s32, s32, s32, s32);
void SetChildInterestFlags(void*, u32);
void PlayPlayerActionMotion(s32, s32, s32, s32, s32, s32);
void PlayPlayerActionMotionAtSpeed(s32, s32, s32, s32, s32, s32, f32);
void PlayHorseActionMotion(s32, s32, s32);
void PlayActorMotionSequence(s32, s32);
void SetActorDisplayExpression(s32, s32);
void SetActorDisplayHeldModel(s32, s32);
Task* ConstructShortcutMenu(void*);
void TryOpenShortcutMenu(Task*);
void TryOpenDialogueWindow(void*, s32, s32, s32, s32, s32, s32, s32);
u8 IsActorControlledByEvent(void*, s32);
void* SetAnimationEventTrack(void*, u32);
s32 GetAnimationEventTrack(s32);
u8 IsCurrentMotionFinished(const void*);
void ClearMotionChildAttachment(void*);
extern void* gRuntimeState;
extern u8* gEventManager;
extern void* gDialogTask;
extern GXColor lbl_8034CC78;
extern GXColor lbl_8034A214;
}

static inline s32 PrimaryItem(void* items) {
    return Field<s32>(items, 0x144);
}

static inline s32 SecondaryItem(void* items) {
    return Field<s32>(items, 0x148);
}

static inline void SetSecondaryItem(void* items, s32 item) {
    Field<s32>(items, 0x148) = item;
}

static inline void PlayAction(void* self, s32 action, s32 variant) {
    PlayPlayerActionMotion(Field<s32>(self, 0xBC), action, variant, PrimaryItem(Field<void*>(self, 0x135C)),
                SecondaryItem(Field<void*>(self, 0x135C)), 4);
}

extern "C" {
void PlayPlayerConditionAction(u8* self, const s32* params) {
    PlayActorMotionSequence(Field<s32>(self, 0xBC),
                SelectPlayerActionMotion(self + 0xC0, params[0], 0x35, PrimaryItem(Field<void*>(self, 0x135C)),
                            SecondaryItem(Field<void*>(self, 0x135C)), 4, 0));
    SetActorDisplayExpression(Field<s32>(self, 0xBC), params[1]);
    SetAnimationEventTrack(self + 0xC4, GetAnimationEventTrack(params[2]));
}

void OpenPlayerShortcutMenu(u8* self) {
    StopPlayerMovement(self, 1);
    PlayAction(self, 0, 0x35);
    void* storage = operator new(0xED0, "ObjectSyosakuState.cpp", 0x48A);
    Task* task = static_cast<Task*>(storage);
    if (task) {
        task = ConstructShortcutMenu(storage);
    }
    Field<Task*>(self, 0x1358) = task;
    TryOpenShortcutMenu(Field<Task*>(self, 0x1358));
    gTasks->Register(Field<Task*>(self, 0x1358), 0xD002);
    gClock->running = false;
}

void FinishPlayerConditionMotion(void* self) {
    if (IsCurrentMotionFinished(Field<u8*>(self, 0xBC) + 0x54)) {
        ChangePlayerState(self, 0);
        gClock->running = true;
    }
}

void BeginPlayerShortRest(void* self) {
    PlayAction(self, 0x12, 0x35);
    gClock->running = false;
}

void BeginPlayerSceneEntry(void* self) {
    void* context = gRuntimeState;
    if (!Field<u8>(context, 0x3F2)) {
        PlayAction(self, 1, Field<s32>(self, 0x138C));
    } else {
        Field<s32>(Field<void*>(context, 0x3BC), 0x58) = 0;
        SetActorDisplayHeldModel(Field<s32>(context, 0x3BC), Field<s32>(Field<void*>(self, 0xBC), 0x14));
        typedef Method0<0x20, 8, s32> ActionProvider;
        PlayHorseActionMotion(Field<s32>(context, 0x3BC), 0,
                    Field<ActionProvider*>(context, 0x3E0)->Invoke());
        PlayPlayerActionMotion(Field<s32>(self, 0xBC), 0x4F, 0x35, 0, 0, 4);
    }
    Field<s32>(self, 0x1368) = 0;
}

void OpenPlayerActionMessage(void* self) {
    if (Field<u8>(gRuntimeState, 0x3F2)) {
        PlayPlayerActionMotion(Field<s32>(self, 0xBC), 0x4E, 0x35, 0, 0, 4);
    } else {
        PlayAction(self, 0, Field<s32>(self, 0x138C));
    }
    TryOpenDialogueWindow(gDialogTask, 1, Field<s32>(self, 0x14C0), Field<s32>(self, 0x14C4), -1, 0x70, 0,
                0);
    gClock->running = false;
}

void BeginPlayerAnimalCall(u8* self) {
    StopPlayerMovement(self, 1);
    PlayAction(self, 0xE, Field<s32>(self, 0x138C));
    Field<s32>(self, 0x1368) = 0;
    Field<u8>(self, 0x14C8) = 1;
    gScreenEffects->fade.Start(lbl_8034CC78, lbl_8034A214, 0.2f, false, false);
}

void BeginPlayerCallInPlace(u8* self) {
    StopPlayerMovement(self, 1);
    Field<s32>(self, 0x1368) = 0;
    Field<u8>(self, 0x14C8) = 1;
    PlayAction(self, 0xE, Field<s32>(self, 0x138C));
}

void BeginPlayerTargetCheck(void* self) {
    gClock->running = false;
    PlayAction(self, 0xA, Field<s32>(self, 0x138C));
    SetPlayerActionMaskForCarriedActor(self, SecondaryItem(Field<void*>(self, 0x135C)), 0);
    Field<s32>(self, 0x1368) = 0;
}

void BeginPlayerOffer(void* self) {
    PlayAction(self, 0x26, Field<s32>(self, 0x138C));
    Field<s32>(self, 0x1368) = 0;
    SetChildInfluenceFromTargetIdAndItem(self, Field<s32>(self, 0x1388), PrimaryItem(Field<void*>(self, 0x135C)));
}

void BeginPlayerActorPickup(void* self) {
    SetSecondaryItem(Field<void*>(self, 0x135C), Field<s32>(self, 0x1388));
    SetActorDisplayHeldModel(Field<s32>(self, 0xBC), Field<s32>(gRuntimeState, 0x3EC));
    PlayAction(self, 0x56, Field<s32>(self, 0x138C));
    Field<s32>(self, 0x1368) = 0;
    SetPlayerActionMaskForCarriedActor(self, SecondaryItem(Field<void*>(self, 0x135C)), 0);
}

void BeginPlayerPutDown(void* self) {
    PlayAction(self, 0x57, Field<s32>(self, 0x138C));
    Field<s32>(self, 0x1368) = 0;
}

void BeginPlayerPetting(void* self) {
    SetChildInterestFlags(roomActors, 2);
    PlayAction(self, 0x37, Field<s32>(self, 0x138C));
    Field<s32>(self, 0x1368) = 0;
}

void BeginPlayerAnimalWash(void* self) {
    void* items = Field<void*>(self, 0x135C);
    AwardPlayerActionSkillPoints(items, 0x19, PrimaryItem(items), Field<s32>(self, 0x138C), 1);
    SetChildInterestFlags(roomActors, 2);
    PlayAction(self, 0x2C, Field<s32>(self, 0x138C));
    Field<s32>(self, 0x1368) = 0;
}

void BeginPlayerBirdThrow(void* self) {
    PlayAction(self, 0x2D, Field<s32>(self, 0x138C));
}

void ReplayPlayerBirdThrowMotion(void* self) {
    PlayAction(self, 0x2D, Field<s32>(self, 0x138C));
}

void FinishPlayerBirdThrow(void* self) {
    ClearMotionChildAttachment(Field<u8*>(self, 0xBC) + 0x54);
    SetSecondaryItem(Field<void*>(self, 0x135C), 0);
    PlayAction(self, 0, Field<s32>(self, 0x138C));
}

void StopPlayerMovement(u8* self, u8 resetAction) {
    Field<f32>(self, 0x136C) = 0.0f;
    Field<f32>(self, 0x1370) = 0.0f;
    SetAnimationEventTrack(self + 0xC4, 0);
    if (resetAction && !IsActorControlledByEvent(gEventManager + 0x60, 0)) {
        PlayPlayerActionMotionAtSpeed(Field<s32>(self, 0xBC), 0, 0x35, PrimaryItem(Field<void*>(self, 0x135C)),
                    SecondaryItem(Field<void*>(self, 0x135C)), 4,
                    30.0f * Field<f32>(self, 0x1370) / 1.5f);
    }
}

void DrawActorDisplay(void*);

s32 DrawPlayerActor(void* self, u32 events) {
    Field<u32>(self, 0x1384) = events;
    DrawActorDisplay(Field<void*>(self, 0xBC));
    if (Field<s32>(self, 0x1364) == 0x9C) {
        Field<GplInstance*>(self, 0x1454)->Draw(gCamera->View(), 0);
    }
    return 0;
}
}

extern "C" void GetPlayerActorTarget(void* self, s32* result) {
    s32 variant;
    switch (Field<s32>(self, 0x1364)) {
    case 0:
    case 1:
        variant = 1;
        break;
    default:
        variant = 2;
        break;
    }
    result[0] = 0xD;
    result[1] = variant;
}
