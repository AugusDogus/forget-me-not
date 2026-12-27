#include "dolphin/mtx.h"
#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/SavedPositions.h"
#include "game/states/ObjectSyosakuState.h"

struct TurnController;
struct PlayerActorDisplay;
struct MotionSequence;

struct PlayerStamina {
    u8 data[0x150];
    s32 recoveryRate;
    u32 cost;
};

extern "C" {
void ApplyPlayerActionStaminaCost(PlayerStamina*);
s32 ApplyPlayerActionStaminaRecovery(PlayerStamina*);
s32 ResolveActorSlot(s32 actor);
void BeginTurnTowardPoint(TurnController*, const Vec* target, const Vec* position, const Vec* direction);
u32 GetMotionStepAction(const MotionSequence*);
extern const u16 lbl_802929E0[];
extern const u16 lbl_80292A14[];
extern GameClock* gClockAlias;

void UpdatePlayerStaminaFromMotion(ObjectSyosakuState* player) {
    const PlayerActorDisplay* display = Field<PlayerActorDisplay*>(player, 0xBC);
    s32 action = GetMotionStepAction(&Field<MotionSequence>(display, 0x54));
    PlayerStamina*& stamina = Field<PlayerStamina*>(player, 0x135C);
    if (action >= 0x40) {
        s32 index = action - 0x40;
        stamina->cost = lbl_80292A14[index];
        ApplyPlayerActionStaminaCost(stamina);
        return;
    }
    stamina->recoveryRate = lbl_802929E0[action];
    ApplyPlayerActionStaminaRecovery(stamina);
}

void BeginPlayerDialogueTurn(ObjectSyosakuState* player) {
    gClockAlias->running = false;
    s32 slot = ResolveActorSlot(Field<s32>(player, 0x1388));
    BeginTurnTowardPoint(&Field<TurnController>(player, 0x1434), &gSaveGame->positions[slot],
                         &Field<Vec>(player, 0x4C), &Field<Vec>(player, 0x58));
}
}
