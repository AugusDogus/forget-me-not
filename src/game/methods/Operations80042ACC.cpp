#include "game/Field.h"
#include "game/Item.h"

struct PlayerActor;
struct PlayerStatus;
struct FishingManager;

#ifdef AWL_HOST
#include "game/PlayerStatus.h"
#else
struct PlayerGauge {
    s32 value;
    s32 maximum;
    s32 minimum;
};

#endif

extern "C" {
void StopPlayerMovement(PlayerActor*, s32);
void ChangePlayerState(PlayerActor*, s32);
u8 TryEnterPlayerConditionState(PlayerActor*, s32, s32, s32, s32, s32, s32, s32);
s32 GetStaminaRecoveryFullnessFactor(PlayerStatus*);
s32 GetStaminaRecoveryMoodFactor(PlayerStatus*);
s32 GetPlayerAwakeStaminaFactor(PlayerStatus*);
u8 TryBeginFishingReel(FishingManager*);
extern const ItemInfo itemTableBytes[];
extern u32 padCopyStatus[];
extern FishingManager* gFishingManager;

void HandleMountedMenuInput(PlayerActor* self) {
    if (padCopyStatus[2] & 0x1000) {
        StopPlayerMovement(self, 0);
        ChangePlayerState(self, 0x27);
        return;
    }
    if (padCopyStatus[2] & 0x400) {
        StopPlayerMovement(self, 0);
        ChangePlayerState(self, 0x28);
    }
}

void HandlePlayerReelInput(PlayerActor* self) {
    if (padCopyStatus[2] & 0x100) {
        if (TryBeginFishingReel(gFishingManager)) {
            ChangePlayerState(self, 0xE7);
            return;
        }
        ChangePlayerState(self, 0xE6);
    }
}

void CheckChildHoldInterrupts(PlayerActor* self) {
    if (!TryEnterPlayerConditionState(self, 0xBA, 0xBC, 0xF3, 0xF3, 0xF3, 0xC1, 0xC1) &&
        (padCopyStatus[2] & 0x1000)) {
        ChangePlayerState(self, 0x27);
    }
}

PlayerStatus* ApplyItemFullness(PlayerStatus* self, s32 item) {
#ifdef AWL_HOST
    Gauge<s32>& fullness = self->fullness;
#else
    PlayerGauge& fullness = Field<PlayerGauge>(self, 0x14);
#endif
    // The fullness calculation reads the item field as an unsigned halfword.
    fullness.value += Field<u16>(&itemTableBytes[item], 0xE) * 190000U / 100U / 10U;
    s32 result = fullness.value;
    if (result < fullness.minimum) {
        fullness.value = fullness.minimum;
        return self;
    }
    if (fullness.maximum < result) {
        fullness.value = fullness.maximum;
        return self;
    }
    return self;
}

s32 ApplyPlayerActionStaminaRecovery(PlayerStatus* self) {
#ifdef AWL_HOST
    Gauge<s32>& stamina = self->stamina;
#else
    PlayerGauge& stamina = Field<PlayerGauge>(self, 4);
#endif
    s32 divisor = GetPlayerAwakeStaminaFactor(self) * 20000;
#ifdef AWL_HOST
    s32& recoveryRate = self->recoveryRate;
#else
    s32& recoveryRate = Field<s32>(self, 0x150);
#endif
    stamina.value += recoveryRate * 200 *
        (GetStaminaRecoveryFullnessFactor(self) + GetStaminaRecoveryMoodFactor(self)) / divisor;
    // The caller gets the value before the gauge limits are applied.
    s32 result = stamina.value;
    if (result < stamina.minimum) {
        stamina.value = stamina.minimum;
    } else if (stamina.maximum < result) {
        stamina.value = stamina.maximum;
    }
    return result;
}
}
