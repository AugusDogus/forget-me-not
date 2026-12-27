#include "game/DisplayObject.h"
#include "game/PlayerFields.h"
#ifdef AWL_HOST
#include "game/EventInterpreter.h"
#include "game/RuntimeState.h"
#include "game/AnimalData.h"
#include "sdk/world.h"
#endif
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
#ifdef AWL_HOST
    s32 id = Player(self).status->item;
#else
    s32 id = Field<s32>(PLAYER_FIELD(self, status, void*, 0x135C), 0x144);
#endif
    if (id == NoItem) {
        PLAYER_FIELD(self, primary, GplInstance*, 0x1454)->Initialize();
        return;
    }

    const ItemInfo* item = itemTable;
    item += id;
    u8 category = item->category;
    if (int(category) == 1 || int(category) == 2 || int(category) == 4 || id == 0x4FF) {
        SetItemDisplayModel(&item, &PLAYER_FIELD(self, primary, GplInstance*, 0x1454));
    } else {
        SetItemSymbolModel(&item, &PLAYER_FIELD(self, primary, GplInstance*, 0x1454));
    }
}

#ifdef AWL_HOST
const MotionStep* SelectPlayerActionMotion(ActionState*, s32, s32, s32, s32, s32, u8);
#else
s32 SelectPlayerActionMotion(void*, s32, s32, s32, s32, s32, s32);
#endif
void StopPlayerMovement(u8*, u8);
void ChangePlayerState(void*, s32);
void SetPlayerActionMaskForCarriedActor(void*, s32, s32);
void SetChildInfluenceFromTargetIdAndItem(void*, s32, s32);
#ifndef AWL_HOST
void AwardPlayerActionSkillPoints(void*, s32, s32, s32, s32);
#endif
void SetChildInterestFlags(void*, u32);
#ifdef AWL_HOST
void PlayPlayerActionMotion(ResidentSlot*, s32, s32, s32, s32, s32);
void PlayPlayerActionMotionAtSpeed(ResidentSlot*, s32, s32, s32, s32, s32, f32);
void PlayHorseActionMotion(ResidentSlot*, s32, s32);
void PlayActorMotionSequence(ResidentSlot*, const MotionStep*);
void SetActorDisplayExpression(ResidentSlot*, s32);
void SetActorDisplayHeldModel(ResidentSlot*, ActorModel*);
#else
void PlayPlayerActionMotion(s32, s32, s32, s32, s32, s32);
void PlayPlayerActionMotionAtSpeed(s32, s32, s32, s32, s32, s32, f32);
void PlayHorseActionMotion(s32, s32, s32);
void PlayActorMotionSequence(s32, s32);
void SetActorDisplayExpression(s32, s32);
void SetActorDisplayHeldModel(s32, s32);
#endif
Task* ConstructShortcutMenu(void*);
void TryOpenShortcutMenu(Task*);
#ifdef AWL_HOST
#include "game/DialoguePrompt.h"
#else
void TryOpenDialogueWindow(void*, s32, s32, s32, s32, s32, s32, s32);
#endif
u8 IsActorControlledByEvent(void*, s32);
#ifdef AWL_HOST
AnimationPlayer* SetAnimationEventTrack(AnimationPlayer*, EventTrack*);
EventTrack* GetAnimationEventTrack(s32);
#else
void* SetAnimationEventTrack(void*, u32);
s32 GetAnimationEventTrack(s32);
#endif
u8 IsCurrentMotionFinished(const void*);
void ClearMotionChildAttachment(void*);
#ifndef AWL_HOST
extern void* gRuntimeState;
extern u8* gEventManager;
#endif
extern void* gDialogTask;
extern GXColor lbl_8034CC78;
extern GXColor lbl_8034A214;
}

#ifdef AWL_HOST
static inline s32 PrimaryItem(const PlayerStatus* items) {
    return items->item;
}

static inline s32 SecondaryItem(const PlayerStatus* items) {
    return items->carried;
}

static inline void SetSecondaryItem(PlayerStatus* items, s32 item) {
    items->carried = item;
}
#else
static inline s32 PrimaryItem(void* items) {
    return Field<s32>(items, 0x144);
}

static inline s32 SecondaryItem(void* items) {
    return Field<s32>(items, 0x148);
}

static inline void SetSecondaryItem(void* items, s32 item) {
    Field<s32>(items, 0x148) = item;
}
#endif

static inline void PlayAction(void* self, s32 action, s32 variant) {
    PlayPlayerActionMotion(PLAYER_FIELD(self, display, s32, 0xBC), action, variant, PrimaryItem(PLAYER_FIELD(self, status, void*, 0x135C)),
                SecondaryItem(PLAYER_FIELD(self, status, void*, 0x135C)), 4);
}

extern "C" {
void PlayPlayerConditionAction(u8* self, const s32* params) {
#ifdef AWL_HOST
    PlayerActor& actor = Player(self);
    PlayActorMotionSequence(actor.display, SelectPlayerActionMotion(&actor.animation, params[0], 0x35,
                                                                   actor.status->item, actor.status->carried, 4, 0));
    SetActorDisplayExpression(actor.display, params[1]);
    SetAnimationEventTrack(&actor.motion, GetAnimationEventTrack(params[2]));
#else
    PlayActorMotionSequence(PLAYER_FIELD(self, display, s32, 0xBC),
                SelectPlayerActionMotion(self + 0xC0, params[0], 0x35, PrimaryItem(PLAYER_FIELD(self, status, void*, 0x135C)),
                            SecondaryItem(PLAYER_FIELD(self, status, void*, 0x135C)), 4, 0));
    SetActorDisplayExpression(PLAYER_FIELD(self, display, s32, 0xBC), params[1]);
    SetAnimationEventTrack(self + 0xC4, GetAnimationEventTrack(params[2]));
#endif
}

void OpenPlayerShortcutMenu(u8* self) {
    StopPlayerMovement(self, 1);
    PlayAction(self, 0, 0x35);
#ifdef AWL_HOST
    Task* task = AwlCreateShortcutMenu();
#else
    void* storage = operator new(0xED0, "ObjectSyosakuState.cpp", 0x48A);
    Task* task = static_cast<Task*>(storage);
    if (task) {
        task = ConstructShortcutMenu(storage);
    }
#endif
    PLAYER_FIELD(self, task, Task*, 0x1358) = task;
    TryOpenShortcutMenu(PLAYER_FIELD(self, task, Task*, 0x1358));
    gTasks->Register(PLAYER_FIELD(self, task, Task*, 0x1358), 0xD002);
    gClock->running = false;
}

void FinishPlayerConditionMotion(void* self) {
#ifdef AWL_HOST
    if (IsCurrentMotionFinished(&Player(self).display->playback)) {
#else
    if (IsCurrentMotionFinished(PLAYER_FIELD(self, display, u8*, 0xBC) + 0x54)) {
#endif
        ChangePlayerState(self, 0);
        gClock->running = true;
    }
}

void BeginPlayerShortRest(void* self) {
    PlayAction(self, 0x12, 0x35);
    gClock->running = false;
}

void BeginPlayerSceneEntry(void* self) {
#ifdef AWL_HOST
    PlayerActor& actor = Player(self);
    if (!gRuntimeState->field3F2) {
        PlayAction(self, 1, actor.targetId.kind);
    } else {
        ResidentSlot* horse = gRuntimeState->field3BC;
        horse->playback.first = NULL;
        SetActorDisplayHeldModel(horse, actor.display->resources.model);
        PlayHorseActionMotion(horse, 0, gRuntimeState->field3E0->Sick());
        PlayPlayerActionMotion(actor.display, 0x4F, 0x35, 0, 0, 4);
    }
#else
    void* context = gRuntimeState;
    if (!Field<u8>(context, 0x3F2)) {
        PlayAction(self, 1, PLAYER_FIELD(self, targetId.kind, s32, 0x138C));
    } else {
        Field<s32>(Field<void*>(context, 0x3BC), 0x58) = 0;
        SetActorDisplayHeldModel(Field<s32>(context, 0x3BC), Field<s32>(PLAYER_FIELD(self, display, void*, 0xBC), 0x14));
        typedef Method0<0x20, 8, s32> ActionProvider;
        PlayHorseActionMotion(Field<s32>(context, 0x3BC), 0,
                    Field<ActionProvider*>(context, 0x3E0)->Invoke());
        PlayPlayerActionMotion(PLAYER_FIELD(self, display, s32, 0xBC), 0x4F, 0x35, 0, 0, 4);
    }
#endif
    PLAYER_FIELD(self, timer, s32, 0x1368) = 0;
}

void OpenPlayerActionMessage(void* self) {
#ifdef AWL_HOST
    if (gRuntimeState->field3F2) {
#else
    if (Field<u8>(gRuntimeState, 0x3F2)) {
#endif
        PlayPlayerActionMotion(PLAYER_FIELD(self, display, s32, 0xBC), 0x4E, 0x35, 0, 0, 4);
    } else {
        PlayAction(self, 0, PLAYER_FIELD(self, targetId.kind, s32, 0x138C));
    }
    TryOpenDialogueWindow(gDialogTask, 1, PLAYER_FIELD(self, message, s32, 0x14C0), PLAYER_FIELD(self, argument, s32, 0x14C4), -1, 0x70, 0,
                0);
    gClock->running = false;
}

void BeginPlayerAnimalCall(u8* self) {
    StopPlayerMovement(self, 1);
    PlayAction(self, 0xE, PLAYER_FIELD(self, targetId.kind, s32, 0x138C));
    PLAYER_FIELD(self, timer, s32, 0x1368) = 0;
    PLAYER_FIELD(self, callPending, u8, 0x14C8) = 1;
    gScreenEffects->fade.Start(lbl_8034CC78, lbl_8034A214, 0.2f, false, false);
}

void BeginPlayerCallInPlace(u8* self) {
    StopPlayerMovement(self, 1);
    PLAYER_FIELD(self, timer, s32, 0x1368) = 0;
    PLAYER_FIELD(self, callPending, u8, 0x14C8) = 1;
    PlayAction(self, 0xE, PLAYER_FIELD(self, targetId.kind, s32, 0x138C));
}

void BeginPlayerTargetCheck(void* self) {
    gClock->running = false;
    PlayAction(self, 0xA, PLAYER_FIELD(self, targetId.kind, s32, 0x138C));
    SetPlayerActionMaskForCarriedActor(self, SecondaryItem(PLAYER_FIELD(self, status, void*, 0x135C)), 0);
    PLAYER_FIELD(self, timer, s32, 0x1368) = 0;
}

void BeginPlayerOffer(void* self) {
    PlayAction(self, 0x26, PLAYER_FIELD(self, targetId.kind, s32, 0x138C));
    PLAYER_FIELD(self, timer, s32, 0x1368) = 0;
    SetChildInfluenceFromTargetIdAndItem(self, PLAYER_FIELD(self, target, s32, 0x1388), PrimaryItem(PLAYER_FIELD(self, status, void*, 0x135C)));
}

void BeginPlayerActorPickup(void* self) {
    SetSecondaryItem(PLAYER_FIELD(self, status, void*, 0x135C), PLAYER_FIELD(self, target, s32, 0x1388));
#ifdef AWL_HOST
    SetActorDisplayHeldModel(Player(self).display, gRuntimeState->carriedModel);
#else
    SetActorDisplayHeldModel(PLAYER_FIELD(self, display, s32, 0xBC), Field<s32>(gRuntimeState, 0x3EC));
#endif
    PlayAction(self, 0x56, PLAYER_FIELD(self, targetId.kind, s32, 0x138C));
    PLAYER_FIELD(self, timer, s32, 0x1368) = 0;
    SetPlayerActionMaskForCarriedActor(self, SecondaryItem(PLAYER_FIELD(self, status, void*, 0x135C)), 0);
}

void BeginPlayerPutDown(void* self) {
    PlayAction(self, 0x57, PLAYER_FIELD(self, targetId.kind, s32, 0x138C));
    PLAYER_FIELD(self, timer, s32, 0x1368) = 0;
}

void BeginPlayerPetting(void* self) {
    SetChildInterestFlags(roomActors, 2);
    PlayAction(self, 0x37, PLAYER_FIELD(self, targetId.kind, s32, 0x138C));
    PLAYER_FIELD(self, timer, s32, 0x1368) = 0;
}

void BeginPlayerAnimalWash(void* self) {
#ifdef AWL_HOST
    PlayerStatus* items = Player(self).status;
#else
    void* items = PLAYER_FIELD(self, status, void*, 0x135C);
#endif
    AwardPlayerActionSkillPoints(items, 0x19, PrimaryItem(items), PLAYER_FIELD(self, targetId.kind, s32, 0x138C), 1);
    SetChildInterestFlags(roomActors, 2);
    PlayAction(self, 0x2C, PLAYER_FIELD(self, targetId.kind, s32, 0x138C));
    PLAYER_FIELD(self, timer, s32, 0x1368) = 0;
}

void BeginPlayerBirdThrow(void* self) {
    PlayAction(self, 0x2D, PLAYER_FIELD(self, targetId.kind, s32, 0x138C));
}

void ReplayPlayerBirdThrowMotion(void* self) {
    PlayAction(self, 0x2D, PLAYER_FIELD(self, targetId.kind, s32, 0x138C));
}

void FinishPlayerBirdThrow(void* self) {
#ifdef AWL_HOST
    ClearMotionChildAttachment(&Player(self).display->playback);
#else
    ClearMotionChildAttachment(PLAYER_FIELD(self, display, u8*, 0xBC) + 0x54);
#endif
    SetSecondaryItem(PLAYER_FIELD(self, status, void*, 0x135C), 0);
    PlayAction(self, 0, PLAYER_FIELD(self, targetId.kind, s32, 0x138C));
}

void StopPlayerMovement(u8* self, u8 resetAction) {
    PLAYER_FIELD(self, targetSpeed, f32, 0x136C) = 0.0f;
    PLAYER_FIELD(self, speed, f32, 0x1370) = 0.0f;
#ifdef AWL_HOST
    SetAnimationEventTrack(&Player(self).motion, NULL);
    if (resetAction && !IsActorControlledByEvent(&gEventManager->script, 0)) {
#else
    SetAnimationEventTrack(self + 0xC4, 0);
    if (resetAction && !IsActorControlledByEvent(gEventManager + 0x60, 0)) {
#endif
        PlayPlayerActionMotionAtSpeed(PLAYER_FIELD(self, display, s32, 0xBC), 0, 0x35, PrimaryItem(PLAYER_FIELD(self, status, void*, 0x135C)),
                    SecondaryItem(PLAYER_FIELD(self, status, void*, 0x135C)), 4,
                    30.0f * PLAYER_FIELD(self, speed, f32, 0x1370) / 1.5f);
    }
}

void DrawActorDisplay(void*);

s32 DrawPlayerActor(void* self, u32 events) {
    PLAYER_FIELD(self, events, u32, 0x1384) = events;
    DrawActorDisplay(PLAYER_FIELD(self, display, void*, 0xBC));
    if (PLAYER_FIELD(self, state, s32, 0x1364) == 0x9C) {
        PLAYER_FIELD(self, primary, GplInstance*, 0x1454)->Draw(gCamera->View(), 0);
    }
    return 0;
}
}

extern "C" void GetPlayerActorTarget(void* self, s32* result) {
    s32 variant;
    switch (PLAYER_FIELD(self, state, s32, 0x1364)) {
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
