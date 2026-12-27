#include "dolphin/mtx.h"
#include "game/Field.h"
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
void AwardPlayerActionSkillPoints(void*, s32, s32, s32, s32);
void PlayPlayerActionMotion(s32, s32, s32, s32, s32, s32);
void PlayPlayerActionVariant(s32, s32, s32, s32, s32, s32);
void SetActorDisplayHeldModel(s32, s32);
void AimActorDisplayAtTarget(s32, Vec*, f32);
void RefreshFieldCameraPlane(void*);
void AdjustFieldCameraForTerrain(void*);
s32 PlaySoundEffect(u8*, s32, s32);
s32 ResolveActorSlot(s32);
s32 UsesLowInteractionCamera(s32, u32);
extern u32 padCopyStatus[];
extern void* gRuntimeState;
extern void* gSaveGame;
extern u8* gSoundManager;
extern void* gFieldView;
extern GXColor lbl_8034CC7C;
extern GXColor lbl_8034A21C;
}

static inline s32 PrimaryItem(void* items) {
    return Field<s32>(items, 0x144);
}

static inline s32 SecondaryItem(void* items) {
    return Field<s32>(items, 0x148);
}

static inline void PlayAction(void* self, s32 action) {
    PlayPlayerActionMotion(Field<s32>(self, 0xBC), action, Field<s32>(self, 0x138C),
                PrimaryItem(Field<void*>(self, 0x135C)), SecondaryItem(Field<void*>(self, 0x135C)),
                4);
}

static inline void UpdateSound(void* self) {
    if (padCopyStatus[2] & 0x02000000) {
        Field<u8>(self, 0x14C8) = 0;
    }
    ++Field<s32>(self, 0x1368);
    if (Field<s32>(self, 0x1368) == 40) {
        u8* audio = gSoundManager;
        s32 sound = 0xEC;
        if (Field<u8>(self, 0x14C8)) {
            sound = 0xD5;
        }
        PlaySoundEffect(audio, sound, 0);
    }
}

extern "C" {
void BeginPlayerItemConsumption(void* self) {
    s32 action;
    s32 secondary;
    void* items = Field<void*>(self, 0x135C);
    s32 primary = Field<s32>(items, 0x144);
    const ItemInfo& info = itemTable[primary];
    action = 0x20;
    if (info.flags & 2) {
        action = 0x1F;
    }
    secondary = Field<s32>(items, 0x148);
    PlayPlayerActionMotion(Field<s32>(self, 0xBC), action, 0x35, primary, secondary,
                GetPlayerConsumeReaction(items, primary));
}

static inline void SetCameraPosition(void* camera, Vec position) {
    Field<Vec>(camera, 0) = position;
    RefreshFieldCameraPlane(camera);
    AdjustFieldCameraForTerrain(camera);
}

void UpdatePlayerSceneEntryView(void* self, StateEvent*) {
    SetCameraPosition(gFieldView, Field<Vec>(self, 0x4C));
    if (Field<s32>(self, 0x1368) == 2 && SecondaryItem(Field<void*>(self, 0x135C)) != 0) {
        Field<s32>(Field<void*>(self, 0xBC), 0x58) = 0;
        SetActorDisplayHeldModel(Field<s32>(self, 0xBC), Field<s32>(gRuntimeState, 0x3EC));
        PlayAction(self, 1);
    }
    ++Field<s32>(self, 0x1368);
}

void ShowAnimalCallCloseUp(void*) {
    Field<f32>(gFieldView, 0x30) = 2.0f;
    Vec offset = {0.0f, 1.2f, 0.0f};
    Field<Vec>(gFieldView, 0xC) = offset;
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
    SetPlayerActionMaskForCarriedActor(self, SecondaryItem(Field<void*>(self, 0x135C)), 0);
    SetChildInfluenceFromResident(self, Field<s32>(self, 0x1388));
    if (SecondaryItem(Field<void*>(self, 0x135C)) != 2 && !Field<u8>(gSaveGame, 0x14D35)) {
        GameClock* clock = gClock;
        PlayPlayerActionVariant(Field<s32>(self, 0xBC), 0x19, Field<s32>(self, 0x138C),
                    PrimaryItem(Field<void*>(self, 0x135C)),
                    SecondaryItem(Field<void*>(self, 0x135C)),
                    UsesLowInteractionCamera(ResolveActorSlot(Field<s32>(self, 0x1388)), clock->Chapter()));
    }
    Field<s32>(self, 0x1368) = 0;
}

void BlendPlayerDialogueGaze(void* self, StateEvent*) {
    Vec point;
    GetResidentLookAtPoint(self, &point, ResolveActorSlot(Field<s32>(self, 0x1388)));
    if (SecondaryItem(Field<void*>(self, 0x135C)) != 2) {
        ++Field<s32>(self, 0x1368);
        AimActorDisplayAtTarget(Field<s32>(self, 0xBC), &point,
                    (Field<s32>(self, 0x1368) > 10 ? 10 : Field<s32>(self, 0x1368)) / 10.0f);
    }
}

void BeginPlayerShowMotion(void* self) {
    gClock->running = false;
    SetPlayerActionMaskForCarriedActor(self, SecondaryItem(Field<void*>(self, 0x135C)), 0);
    SetChildInfluenceFromResident(self, Field<s32>(self, 0x1388));
    PlayPlayerActionVariant(Field<s32>(self, 0xBC), 0x1C, Field<s32>(self, 0x138C),
                PrimaryItem(Field<void*>(self, 0x135C)), SecondaryItem(Field<void*>(self, 0x135C)),
                UsesLowInteractionCamera(ResolveActorSlot(Field<s32>(self, 0x1388)), gClock->Chapter()));
    Field<s32>(self, 0x1368) = 0;
}

void BeginPlayerMilking(void* self) {
    void* items = Field<void*>(self, 0x135C);
    s32 primary = PrimaryItem(items);
    if (int(itemTable[primary].category) == 5) {
        AwardPlayerActionSkillPoints(items, 0xF, primary, Field<s32>(self, 0x138C), 1);
        items = Field<void*>(self, 0x135C);
        AwardToolGroupPoints(items, PrimaryItem(items));
        items = Field<void*>(self, 0x135C);
        IncrementToolUseCount(items, PrimaryItem(items));
    } else {
        AwardPlayerActionSkillPoints(items, 0x13, primary, Field<s32>(self, 0x138C), 1);
    }
    SetChildInfluenceFromHeldItem(self, PrimaryItem(Field<void*>(self, 0x135C)));
    PlayAction(self, 0x2E);
    Field<s32>(self, 0x1368) = 0;
}
}
