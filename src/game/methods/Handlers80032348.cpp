#include "dolphin/gx/GXStruct.h"
#include "dolphin/mtx.h"
#include "game/Field.h"
#include "game/PlayerStatus.h"

struct FishingData;
struct PlayerActor;
struct Rucksack;
struct SceneController;
struct ScreenFade;
struct SoundManager;

struct PlayerInteraction {
    PlayerStatus* status;
    Rucksack* bag;
    s32 state;
    s32 timer;
    f32 speed;
    f32 distance;
    Vec movement;
    u8 flag1380;
    u32 events;
    s32 target;
};

extern "C" {
void RefreshPlayerHeldItemModel(PlayerActor*);
void ChangePlayerState(PlayerActor*, s32);
void AdvancePlayerState(PlayerActor*);
void GetResidentLookAtPoint(PlayerActor*, Vec*, s32);
bool HasRucksackSpace(const Rucksack*);
bool CanChangeRucksackItem(const Rucksack*, s32, s32);
bool HasRucksackItem(const Rucksack*, s32);
bool ChangeRucksackItem(Rucksack*, s32, s32, s32);
void AimActorDisplayAtTarget(void*, const Vec*, f32);
s32 PlaySoundEffect(SoundManager*, s32, s32);
s32 ResolveActorSlot(s32);
void ClearFishingData(FishingData*);
void RequestSceneChange(SceneController*, int, bool);
u8 IsCurrentMotionFinished(const void*);
void ClearMotionChildAttachment(void*);
void StartScreenFadeBetweenColors(ScreenFade*, GXColor, GXColor, f32, bool, bool);
bool IsScreenFading(const ScreenFade*);
extern u8* gRuntimeState;
extern ScreenFade* gScreenEffectsAlias;
extern void* gSaveGame;
extern SoundManager* gSoundManager;
extern SceneController* gSceneController;
extern GXColor lbl_8034A204;
extern GXColor lbl_8034A224;
extern GXColor lbl_8034CC70;
extern GXColor lbl_8034CC80;

void TryStowHeldItem(PlayerActor* self) {
    Rucksack* bag = &Field<Rucksack>(gSaveGame, 0x50);
    PlayerStatus*& status = Field<PlayerStatus*>(self, 0x135C);
    s32& message = Field<s32>(self, 0x14C0);
    s32& argument = Field<s32>(self, 0x14C4);
    if (HasRucksackItem(bag, status->item)) {
        if (!CanChangeRucksackItem(bag, status->item, 1)) {
            message = 0x33;
            argument = 0;
            ChangePlayerState(self, 0x2A);
            return;
        }
        ChangePlayerState(self, 7);
        return;
    }
    if (!HasRucksackSpace(bag)) {
        message = 0x33;
        argument = 1;
        ChangePlayerState(self, 0x2A);
        return;
    }
    ChangePlayerState(self, 7);
}

void FinishPlayerItemPickup(PlayerActor* self) {
    if (IsCurrentMotionFinished(Field<u8*>(self, 0xBC) + 0x54)) {
        ChangePlayerState(self, 0);
    }
}

void StowPlayerItemBeforeShortcut(PlayerActor* self) {
    if (IsCurrentMotionFinished(Field<u8*>(self, 0xBC) + 0x54)) {
        PlayerStatus*& status = Field<PlayerStatus*>(self, 0x135C);
        ChangeRucksackItem(Field<Rucksack*>(self, 0x1360), status->item, 1, -1);
        ClearMotionChildAttachment(Field<u8*>(self, 0xBC) + 0x54);
        status->item = 0;
        RefreshPlayerHeldItemModel(self);
        AdvancePlayerState(self);
    }
}

void FinishPlayerItemStow(PlayerActor* self) {
    if (IsCurrentMotionFinished(Field<u8*>(self, 0xBC) + 0x54)) {
        PlayerStatus*& status = Field<PlayerStatus*>(self, 0x135C);
        ChangeRucksackItem(Field<Rucksack*>(self, 0x1360), status->item, 1, -1);
        ClearMotionChildAttachment(Field<u8*>(self, 0xBC) + 0x54);
        status->item = 0;
        RefreshPlayerHeldItemModel(self);
        ChangePlayerState(self, 1);
    }
}

void FinishPlayerItemEquip(PlayerActor* self) {
    if (IsCurrentMotionFinished(Field<u8*>(self, 0xBC) + 0x54)) {
        PlaySoundEffect(gSoundManager, 0x101, 0);
        ChangePlayerState(self, 1);
    }
}

void CompletePlayerShortRestMotion(PlayerActor* self) {
    if (IsCurrentMotionFinished(Field<u8*>(self, 0xBC) + 0x54)) {
        PlayerStatus*& status = Field<PlayerStatus*>(self, 0x135C);
        SchedulePlayerShortRest(status);
        ApplyPlayerShortRest(status);
        if (gRuntimeState[0x3F1]) {
            ClearFishingData(&Field<FishingData>(gRuntimeState, 0x50));
        }
        AdvancePlayerState(self);
    }
}

void StartPlayerShortRestFade() {
    StartScreenFadeBetweenColors(gScreenEffectsAlias, lbl_8034CC70, lbl_8034A204, 0.5f, false, false);
}

void RequestPlayerShortRestScene() {
    if (!IsScreenFading(gScreenEffectsAlias)) {
        RequestSceneChange(gSceneController, 0x1D, false);
    }
}

void FinishPlayerItemConsumption(PlayerActor* self) {
    if (IsCurrentMotionFinished(Field<u8*>(self, 0xBC) + 0x54)) {
        PlayerStatus*& status = Field<PlayerStatus*>(self, 0x135C);
        ApplyItemMoodEffect(status, status->item);
        ApplyPlayerMedicineEffects(status, status->item);
        ClearMotionChildAttachment(Field<u8*>(self, 0xBC) + 0x54);
        status->item = 0;
        RefreshPlayerHeldItemModel(self);
        ChangePlayerState(self, 0);
    }
}

void RequestPlayerRucksackAfterFade() {
    if (!IsScreenFading(gScreenEffectsAlias)) {
        RequestSceneChange(gSceneController, 0x11, false);
    }
}

void RequestPlayerMapMenuAfterFade() {
    if (!IsScreenFading(gScreenEffectsAlias)) {
        RequestSceneChange(gSceneController, 0x12, false);
    }
}

void AdvanceAfterAnimalCallMotion(PlayerActor* self) {
    if (IsCurrentMotionFinished(Field<u8*>(self, 0xBC) + 0x54)) {
        AdvancePlayerState(self);
    }
}

void FadeOutAnimalCallCloseUp() {
    StartScreenFadeBetweenColors(gScreenEffectsAlias, lbl_8034CC80, lbl_8034A224, 0.2f, false, false);
}

void FinishPlayerCallInPlace(PlayerActor* self) {
    if (IsCurrentMotionFinished(Field<u8*>(self, 0xBC) + 0x54)) {
        ChangePlayerState(self, 0);
    }
}

void MaintainPlayerDialogueGaze(PlayerActor* self) {
    Vec point;
    const PlayerInteraction& interaction = Field<PlayerInteraction>(self, 0x135C);
    s32 state = interaction.state;
    if ((state == 0xB || state == 0xE || state == 0xD4) && interaction.status->carried != 2) {
        GetResidentLookAtPoint(self, &point, ResolveActorSlot(interaction.target));
        AimActorDisplayAtTarget(Field<u8*>(self, 0xBC), &point, 1.0f);
    }
}

void FinishPlayerItemToss(PlayerActor* self) {
    if (IsCurrentMotionFinished(Field<u8*>(self, 0xBC) + 0x54)) {
        RefreshPlayerHeldItemModel(self);
        ChangePlayerState(self, 0);
    }
}
}
