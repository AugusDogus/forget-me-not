#include "dolphin/mtx.h"
#include "game/PlayerFields.h"
#ifdef AWL_HOST
#include "game/FieldView.h"
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#endif
#include "game/FrameEvents.h"
#include "game/Item.h"
#include "game/ScreenEffect.h"
#include "game/State.h"

extern "C" {
void SetChildInfluenceFromResident(void*, s32);
void SetChildInfluenceFromHeldItem(void*, s32);
void SetPlayerActionMaskForCarriedActor(void*, s32, s32);
void GetResidentLookAtPoint(void*, Vec*, s32);
s32 GetPlayerConsumeReaction(void*, s32);
void AwardToolGroupPoints(void*, s32);
void IncrementToolUseCount(void*, s32);
#ifndef AWL_HOST
void AwardPlayerActionSkillPoints(void*, s32, s32, s32, s32);
#endif
#ifdef AWL_HOST
void PlayPlayerActionMotion(ResidentSlot*, s32, s32, s32, s32, s32);
void PlayPlayerActionVariant(ResidentSlot*, s32, s32, s32, s32, s32);
void SetActorDisplayHeldModel(ResidentSlot*, ActorModel*);
void AimActorDisplayAtTarget(ResidentSlot*, Vec*, f32);
#else
void PlayPlayerActionMotion(s32, s32, s32, s32, s32, s32);
void PlayPlayerActionVariant(s32, s32, s32, s32, s32, s32);
void SetActorDisplayHeldModel(s32, s32);
void AimActorDisplayAtTarget(s32, Vec*, f32);
#endif
void RefreshFieldCameraPlane(void*);
void AdjustFieldCameraForTerrain(void*);
s32 PlaySoundEffect(u8*, s32, s32);
s32 ResolveActorSlot(s32);
s32 UsesLowInteractionCamera(s32, u32);
extern u32 padCopyStatus[];
#ifndef AWL_HOST
extern void* gRuntimeState;
extern void* gSaveGame;
#endif
extern u8* gSoundManager;
#ifndef AWL_HOST
extern void* gFieldView;
#endif
extern GXColor lbl_8034CC7C;
extern GXColor lbl_8034A21C;
}

#ifdef AWL_HOST
static inline s32 PrimaryItem(const PlayerStatus* items) {
    return items->item;
#else
static inline s32 PrimaryItem(void* items) {
#ifdef AWL_HOST
    return items->item;
#else
    return Field<s32>(items, 0x144);
#endif
#endif
}

#ifdef AWL_HOST
static inline s32 SecondaryItem(const PlayerStatus* items) {
    return items->carried;
#else
static inline s32 SecondaryItem(void* items) {
#ifdef AWL_HOST
    return items->carried;
#else
    return Field<s32>(items, 0x148);
#endif
#endif
}

static inline void PlayAction(void* self, s32 action) {
    PlayPlayerActionMotion(PLAYER_FIELD(self, display, s32, 0xBC), action, PLAYER_FIELD(self, targetId.kind, s32, 0x138C),
                PrimaryItem(PLAYER_FIELD(self, status, void*, 0x135C)), SecondaryItem(PLAYER_FIELD(self, status, void*, 0x135C)),
                4);
}

static inline void UpdateSound(void* self) {
    if (padCopyStatus[2] & 0x02000000) {
        PLAYER_FIELD(self, callPending, u8, 0x14C8) = 0;
    }
    ++PLAYER_FIELD(self, timer, s32, 0x1368);
    if (PLAYER_FIELD(self, timer, s32, 0x1368) == 40) {
        u8* audio = gSoundManager;
        s32 sound = 0xEC;
        if (PLAYER_FIELD(self, callPending, u8, 0x14C8)) {
            sound = 0xD5;
        }
        PlaySoundEffect(audio, sound, 0);
    }
}

extern "C" {
void BeginPlayerItemConsumption(void* self) {
    s32 action;
    s32 secondary;
#ifdef AWL_HOST
    PlayerStatus* items = Player(self).status;
    s32 primary = items->item;
#else
    void* items = PLAYER_FIELD(self, status, void*, 0x135C);
    s32 primary = Field<s32>(items, 0x144);
#endif
    const ItemInfo& info = itemTable[primary];
    action = 0x20;
    if (info.flags & 2) {
        action = 0x1F;
    }
#ifdef AWL_HOST
    secondary = items->carried;
#else
    secondary = Field<s32>(items, 0x148);
#endif
    PlayPlayerActionMotion(PLAYER_FIELD(self, display, s32, 0xBC), action, 0x35, primary, secondary,
                GetPlayerConsumeReaction(items, primary));
}

#ifdef AWL_HOST
static inline void SetCameraPosition(FieldView* camera, Vec position) {
    camera->settings.position = position;
#else
static inline void SetCameraPosition(void* camera, Vec position) {
    Field<Vec>(camera, 0) = position;
#endif
    RefreshFieldCameraPlane(camera);
    AdjustFieldCameraForTerrain(camera);
}

void UpdatePlayerSceneEntryView(void* self, StateEvent*) {
    SetCameraPosition(gFieldView, PLAYER_FIELD(self, position, Vec, 0x4C));
    if (PLAYER_FIELD(self, timer, s32, 0x1368) == 2 && SecondaryItem(PLAYER_FIELD(self, status, void*, 0x135C)) != 0) {
#ifdef AWL_HOST
        Player(self).display->playback.first = NULL;
        SetActorDisplayHeldModel(PLAYER_FIELD(self, display, s32, 0xBC), gRuntimeState->carriedModel);
#else
        Field<s32>(PLAYER_FIELD(self, display, void*, 0xBC), 0x58) = 0;
        SetActorDisplayHeldModel(PLAYER_FIELD(self, display, s32, 0xBC), Field<s32>(gRuntimeState, 0x3EC));
#endif
        PlayAction(self, 1);
    }
    ++PLAYER_FIELD(self, timer, s32, 0x1368);
}

void ShowAnimalCallCloseUp(void*) {
#ifdef AWL_HOST
    gFieldView->settings.distance = 2.0f;
#else
    Field<f32>(gFieldView, 0x30) = 2.0f;
#endif
    Vec offset = {0.0f, 1.2f, 0.0f};
#ifdef AWL_HOST
    gFieldView->settings.target = offset;
#else
    Field<Vec>(gFieldView, 0xC) = offset;
#endif
    RefreshFieldCameraPlane(gFieldView);
    gScreenEffects->fade.Start(lbl_8034A21C, lbl_8034CC7C, 0.2f, false, false);
}

void UpdateAnimalCallSound(void* self, StateEvent*) {
    UpdateSound(self);
}

void UpdateCallInPlaceSound(void* self, StateEvent*) {
    UpdateSound(self);
}

void BeginPlayerTalkMotion(void* self) {
    gClock->running = false;
    SetPlayerActionMaskForCarriedActor(self, SecondaryItem(PLAYER_FIELD(self, status, void*, 0x135C)), 0);
    SetChildInfluenceFromResident(self, PLAYER_FIELD(self, target, s32, 0x1388));
#ifdef AWL_HOST
    if (SecondaryItem(PLAYER_FIELD(self, status, void*, 0x135C)) != 2 && !gSaveGame->report.active) {
#else
    if (SecondaryItem(PLAYER_FIELD(self, status, void*, 0x135C)) != 2 && !Field<u8>(gSaveGame, 0x14D35)) {
#endif
        GameClock* clock = gClock;
        PlayPlayerActionVariant(PLAYER_FIELD(self, display, s32, 0xBC), 0x19, PLAYER_FIELD(self, targetId.kind, s32, 0x138C),
                    PrimaryItem(PLAYER_FIELD(self, status, void*, 0x135C)),
                    SecondaryItem(PLAYER_FIELD(self, status, void*, 0x135C)),
                    UsesLowInteractionCamera(ResolveActorSlot(PLAYER_FIELD(self, target, s32, 0x1388)), clock->Chapter()));
    }
    PLAYER_FIELD(self, timer, s32, 0x1368) = 0;
}

void BlendPlayerDialogueGaze(void* self, StateEvent*) {
    Vec point;
    GetResidentLookAtPoint(self, &point, ResolveActorSlot(PLAYER_FIELD(self, target, s32, 0x1388)));
    if (SecondaryItem(PLAYER_FIELD(self, status, void*, 0x135C)) != 2) {
        ++PLAYER_FIELD(self, timer, s32, 0x1368);
        AimActorDisplayAtTarget(PLAYER_FIELD(self, display, s32, 0xBC), &point,
                    (PLAYER_FIELD(self, timer, s32, 0x1368) > 10 ? 10 : PLAYER_FIELD(self, timer, s32, 0x1368)) / 10.0f);
    }
}

void BeginPlayerShowMotion(void* self) {
    gClock->running = false;
    SetPlayerActionMaskForCarriedActor(self, SecondaryItem(PLAYER_FIELD(self, status, void*, 0x135C)), 0);
    SetChildInfluenceFromResident(self, PLAYER_FIELD(self, target, s32, 0x1388));
    PlayPlayerActionVariant(PLAYER_FIELD(self, display, s32, 0xBC), 0x1C, PLAYER_FIELD(self, targetId.kind, s32, 0x138C),
                PrimaryItem(PLAYER_FIELD(self, status, void*, 0x135C)), SecondaryItem(PLAYER_FIELD(self, status, void*, 0x135C)),
                UsesLowInteractionCamera(ResolveActorSlot(PLAYER_FIELD(self, target, s32, 0x1388)), gClock->Chapter()));
    PLAYER_FIELD(self, timer, s32, 0x1368) = 0;
}

void BeginPlayerMilking(void* self) {
#ifdef AWL_HOST
    PlayerStatus* items = Player(self).status;
#else
    void* items = PLAYER_FIELD(self, status, void*, 0x135C);
#endif
    s32 primary = PrimaryItem(items);
    if (int(itemTable[primary].category) == 5) {
        AwardPlayerActionSkillPoints(items, 0xF, primary, PLAYER_FIELD(self, targetId.kind, s32, 0x138C), 1);
        items = PLAYER_FIELD(self, status, void*, 0x135C);
        AwardToolGroupPoints(items, PrimaryItem(items));
        items = PLAYER_FIELD(self, status, void*, 0x135C);
        IncrementToolUseCount(items, PrimaryItem(items));
    } else {
        AwardPlayerActionSkillPoints(items, 0x13, primary, PLAYER_FIELD(self, targetId.kind, s32, 0x138C), 1);
    }
    SetChildInfluenceFromHeldItem(self, PrimaryItem(PLAYER_FIELD(self, status, void*, 0x135C)));
    PlayAction(self, 0x2E);
    PLAYER_FIELD(self, timer, s32, 0x1368) = 0;
}
}
