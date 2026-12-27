#include "dolphin/mtx.h"
#include "game/Field.h"
#include "game/ResidentAction.h"
#include "game/State.h"
#ifdef AWL_HOST
#include "game/ResidentChild.h"
#include "game/ResidentRoute.h"
#include "game/SaveGame.h"
#endif

struct ResidentSleep;
#ifdef AWL_HOST
typedef ChildTurnMotion TurnController;
#else
struct TurnController {
    u32 field00;
    Vec target;
    Vec direction;
    f32 step;
};

struct ChildCarryAction : ResidentAction {
    bool signaled;
};
#endif

extern "C" {
void SetResidentHeading(Resident*, const Vec*);
void PlayResidentStateMotion(Resident*, s32, s32);
void PlayResidentStateMotionAtSpeed(Resident*, s32, s32, f32);
void PlayResidentIndexedMotion(Resident*, s32, s32);
void PlayResidentIndexedMotionAtSpeed(Resident*, s32, s32, f32);
Vec* UpdateTurnDirection(TurnController*);
#ifndef AWL_HOST
extern void* gSaveGame;
#endif

u32 GetSharedPartnerAffectionBonus(ResidentSleep*) {
#ifdef AWL_HOST
    const PlayerStatus& player = gSaveGame->player;
    u32 score = player.farmingSkill.level * (player.farmingSkill.points % 1000) +
                player.ranchingSkill.level * (player.ranchingSkill.points % 1000);
#else
    u32 score = Field<u8>(gSaveGame, 0x11BB2) * (Field<u16>(gSaveGame, 0x11BB0) % 1000) +
                Field<u8>(gSaveGame, 0x11BAE) * (Field<u16>(gSaveGame, 0x11BAC) % 1000);
#endif
    u32 percent;
    if (score >= 1000U) {
        percent = 100;
    } else {
        percent = score * 100 / 1000U;
    }
    return percent * 10 / 100U;
}

#ifdef AWL_HOST
void ApplyResidentMovementMotion(ResidentWalk* self) {
    if (self->action.id != -1) {
        PlayResidentIndexedMotionAtSpeed(self->resident, self->action.id, 0, self->speed);
    } else {
        PlayResidentStateMotionAtSpeed(self->resident, 1, 0, self->speed);
    }
}
#else
void ApplyResidentMovementMotion(ResidentAction* self) {
    s32 motion = Field<s32>(self, 0x10);
    if (motion != -1) {
        PlayResidentIndexedMotionAtSpeed(self->resident, motion, 0, Field<f32>(self, 0x1C));
        return;
    }
    PlayResidentStateMotionAtSpeed(self->resident, 1, 0, Field<f32>(self, 0x1C));
}
#endif

void ApplyResidentStoppedMotion(ResidentAction* self) {
    PlayResidentStateMotion(self->resident, 0, 0);
}

#ifdef AWL_HOST
bool UpdateChildTurnToPlayer(ChildTurnAction* self, u32) {
    SetResidentHeading(self->resident, UpdateTurnDirection(&self->turn));
    return false;
}
#else
bool UpdateChildTurnToPlayer(ResidentAction* self, u32) {
    SetResidentHeading(self->resident, UpdateTurnDirection(&Field<TurnController>(self, 0x20)));
    return false;
}
#endif

s32 HandleInteractiveChildPutDownEvent(ChildCarryAction* self, void* event) {
    if (Field<StateEvent>(event, 0).kind == 28) {
        self->signaled = true;
        return 1;
    }
    return 3;
}

s32 HandleChildPickupEvent(ChildCarryAction* self, void* event) {
    if (Field<StateEvent>(event, 0).kind == 28) {
        PlayResidentIndexedMotion(self->resident, 0x2C, 0);
        self->signaled = true;
        return 1;
    }
    return 3;
}

s32 HandleChildPutDownEvent(ChildCarryAction* self, void* event) {
    if (Field<StateEvent>(event, 0).kind == 28) {
        self->signaled = true;
        return 1;
    }
    return 3;
}
}
