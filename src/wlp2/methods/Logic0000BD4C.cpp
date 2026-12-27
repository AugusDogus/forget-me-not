#include "dolphin/mtx.h"
#include "game/Field.h"
#include "dolphin/types.h"
#include "game/FrameEvents.h"
#include "game/Rucksack.h"
#include "game/ScreenEffect.h"

#ifdef AWL_HOST
#include "game/EventInterpreter.h"
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#include "game/State.h"
#include "wlp2/HybridPlant.h"

namespace Hybrid {
extern "C" {
s32 EnterHybridPlantState(Plant*, s32);
bool IsHybridPlantMotionComplete(const Plant*);
u8 IsHybridPlantTurnComplete(const Plant*);
bool StartHybridPlantTurn(Plant*, Turn*, const Vec*);
u8 IsHybridMessageWindowIdle();
bool HasReachedHybridInspectionThreshold();
void ApplyHybridCropInspectionStats(Plant*, const Result*);
void MarkHybridInspectionBelowThreshold(Plant*, Result*);
bool IsHybridCrossingItem(s32);
bool IsHybridCropItem(s32);
bool TryStartEventById(EventManager*, s32, s32, s32);

s32 HandleHybridPlantInteraction(Plant* self, const StateEvent* event) {
    if (event->kind != 6) {
        return 3;
    }
    self->motion.Reset();
    EnterHybridPlantState(self, 4);
    return 0;
}

s32 FinishHybridPlantSway(Plant* self) {
    if (IsHybridPlantMotionComplete(self)) {
        EnterHybridPlantState(self, 1);
    }
    return 0;
}

s32 FinishHybridPlantTurn(Plant* self) {
    if (IsHybridPlantTurnComplete(self)) {
        EnterHybridPlantState(self, 6);
    }
    return 0;
}

s32 FinishHybridInspectionResult(Plant* self) {
    if (IsHybridMessageWindowIdle()) {
        ApplyHybridCropInspectionStats(self, &self->result);
        EnterHybridPlantState(self, HasReachedHybridInspectionThreshold() ? 0x1A : 0x1B);
    }
    return 0;
}

void PrepareHybridPlantDialogue(Plant* self) {
    self->choice = Choice();
    StartHybridPlantTurn(self, &self->turn, &gSaveGame->positions[0]);
    gClock->running = false;
    gRuntimeState->field49 = true;
}

void PrepareHybridCrossingSelection(Plant* self) {
    gClock->running = false;
    self->result.Reset();
    if (gSaveGame->rucksack.HasSpace()) {
        GXColor from = {0, 0, 0, 0};
        GXColor to = {0, 0, 0, 255};
        gScreenEffects->fade.Start(from, to, 1.0f, true, false);
    } else {
        EnterHybridPlantState(self, 0x13);
    }
}

s32 CheckFirstHybridParent(Plant* self) {
    if (gEventManager->script.Idle()) {
        EnterHybridPlantState(self, IsHybridCrossingItem(gRuntimeState->field3C) ? 0xD : 0x11);
    }
    return 0;
}

s32 CheckSecondHybridParent(Plant* self) {
    if (gEventManager->script.Idle()) {
        bool valid = IsHybridCrossingItem(gRuntimeState->field40) && self->result.type != 7;
        EnterHybridPlantState(self, valid ? 0xE : 0x11);
    }
    return 0;
}

s32 FinishHybridCrossingResultEvent(Plant* self) {
    if (gEventManager->script.Idle()) {
        EnterHybridPlantState(self, 0xF);
    }
    return 0;
}

s32 AdvanceHybridParentReturn(Plant* self) {
    if (gEventManager->script.Idle()) {
        if (++self->step >= self->result.parentCount) {
            gSaveGame->rucksack.Change(self->result.first, 1);
            gSaveGame->rucksack.Change(self->result.second, 1);
            EnterHybridPlantState(self, 0x14);
        } else {
            TryStartEventById(gEventManager, 0x190, self->step, 0);
        }
    }
    return 0;
}

s32 CheckHybridInspectionItem(Plant* self) {
    if (gEventManager->script.Idle()) {
        MarkHybridInspectionBelowThreshold(self, &self->result);
        EnterHybridPlantState(self, IsHybridCropItem(gRuntimeState->field3C) ? 0x17 : 0x19);
    }
    return 0;
}

s32 FinishHybridCropAppraisalEvent(Plant* self) {
    if (gEventManager->script.Idle()) {
        EnterHybridPlantState(self, 0x18);
    }
    return 0;
}

s32 FinishHybridInspectionItemReturn(Plant* self) {
    if (gEventManager->script.Idle() && self->step == 0) {
        if (gSaveGame->player.item == NoItem) {
            gSaveGame->rucksack.Change(self->result.first, 1);
            EnterHybridPlantState(self, 0x1B);
        } else {
            EnterHybridPlantState(self, 9);
        }
    }
    return 0;
}
}
} // namespace Hybrid
#else
extern "C" {
s32 EnterHybridPlantState(void*, s32);
extern const Vec lbl_3_rodata_1680;

s32 HandleHybridPlantInteraction(void* self, const void* event) {
    if (Field<s32>(event, 4) == 6) {
        Vec origin = lbl_3_rodata_1680;
        Vec& target = Field<Vec>(self, 0xF4);
        target.x = origin.x;
        target.y = origin.y;
        target.z = origin.z;
        Vec& position = Field<Vec>(self, 0xE8);
        position.x = target.x;
        position.y = target.y;
        position.z = target.z;
        Field<s32>(self, 0x104) = 0;
        Field<s32>(self, 0x100) = 0;
        Field<s16>(self, 0x10A) = 0;
        Field<s16>(self, 0x108) = 0;
        Field<u8>(self, 0x10C) = 0;
        EnterHybridPlantState(self, 4);
        return 0;
    }
    return 3;
}

u8 IsHybridPlantMotionComplete(void*, void*);
u8 IsHybridPlantTurnComplete(void*, void*);
u8 IsHybridMessageWindowIdle(void*);
u8 HasReachedHybridInspectionThreshold(void*, void*);
void ApplyHybridCropInspectionStats(void*, void*);

s32 FinishHybridPlantSway(u8* self) {
    if (IsHybridPlantMotionComplete(self, self + 0xE8)) {
        EnterHybridPlantState(self, 1);
    }
    return 0;
}

s32 FinishHybridPlantTurn(u8* self) {
    if (IsHybridPlantTurnComplete(self, self + 0x110)) {
        EnterHybridPlantState(self, 6);
    }
    return 0;
}

s32 FinishHybridInspectionResult(u8* self) {
    if (IsHybridMessageWindowIdle(self)) {
        ApplyHybridCropInspectionStats(self, self + 0x138);
        if (HasReachedHybridInspectionThreshold(self, self + 0x138)) {
            EnterHybridPlantState(self, 0x1A);
        } else {
            EnterHybridPlantState(self, 0x1B);
        }
    }
    return 0;
}

void StartHybridPlantTurn(void*, void*, const Vec*);
extern void* gRuntimeState;
extern void* gSaveGame;

void PrepareHybridPlantDialogue(u8* self) {
    Field<s32>(self, 0x128) = 0x31;
    Field<s32>(self, 0x12C) = 0x5E;
    Field<s32>(self, 0x124) = 0xC;
    Field<s16>(self, 0x130) = 0;
    Field<s16>(self, 0x132) = 0;
    Field<s16>(self, 0x134) = 0;
    Field<u8>(self, 0x136) = 0;
    Field<u8>(self, 0x137) = 0;
    Vec position = Field<Vec>(gSaveGame, 0x29C78);
    StartHybridPlantTurn(self, self + 0x110, &position);
    gClock->running = false;
    Field<u8>(gRuntimeState, 0x49) = 1;
}

void ClearTextBuffer(void*);

void PrepareHybridCrossingSelection(u8* self) {
    gClock->running = false;
    ClearTextBuffer(self + 0x138);
    Field<s32>(self, 0x14C) = 0;
    Field<s32>(self, 0x148) = 0;
    Field<s32>(self, 0x144) = 0;
    Field<s32>(self, 0x150) = 6;
    Field<s16>(self, 0x158) = 0;
    Field<u8>(self, 0x15A) = 0;
    Field<u8>(self, 0x15B) = 0;

    if (Field<Rucksack>(gSaveGame, 0x50).HasSpace()) {
        GXColor from = {0, 0, 0, 0};
        GXColor to = {0, 0, 0, 255};
        gScreenEffects->fade.Start(from, to, 1.0f, true, false);
    } else {
        EnterHybridPlantState(self, 0x13);
    }
}

void MarkHybridInspectionBelowThreshold(void*, void*);
u8 IsHybridCrossingItem(s32);
u8 IsHybridCropItem(s32);
s32 TryStartEventById(void*, s32, s32, s32);
extern void* gEventManager;
}

static inline bool MessageFinished(const void* message) {
    bool finished = false;
    if (Field<s32>(message, 0x680) == -1 && Field<s32>(message, 0x58C) == 0) {
        finished = true;
    }
    return finished;
}

extern "C" {
s32 CheckFirstHybridParent(void* self) {
    if (MessageFinished(gEventManager)) {
        if (IsHybridCrossingItem(Field<s32>(gRuntimeState, 0x3C))) {
            EnterHybridPlantState(self, 0xD);
        } else {
            EnterHybridPlantState(self, 0x11);
        }
    }
    return 0;
}

s32 CheckSecondHybridParent(void* self) {
    if (MessageFinished(gEventManager)) {
        if (IsHybridCrossingItem(Field<s32>(gRuntimeState, 0x40))) {
            if (Field<s32>(self, 0x150) == 7) {
                EnterHybridPlantState(self, 0x11);
            } else {
                EnterHybridPlantState(self, 0xE);
            }
        } else {
            EnterHybridPlantState(self, 0x11);
        }
    }
    return 0;
}

s32 FinishHybridCrossingResultEvent(void* self) {
    if (MessageFinished(gEventManager)) {
        EnterHybridPlantState(self, 0xF);
    }
    return 0;
}

s32 AdvanceHybridParentReturn(void* self) {
    if (MessageFinished(gEventManager)) {
        ++Field<s32>(self, 0xE0);
        s32 step = Field<s32>(self, 0xE0);
        if (step >= Field<s16>(self, 0x158)) {
            Field<Rucksack>(gSaveGame, 0x50).Change(Field<s32>(self, 0x144), 1);
            Field<Rucksack>(gSaveGame, 0x50).Change(Field<s32>(self, 0x148), 1);
            EnterHybridPlantState(self, 0x14);
        } else {
            TryStartEventById(gEventManager, 0x190, step, 0);
        }
    }
    return 0;
}

s32 CheckHybridInspectionItem(u8* self) {
    if (MessageFinished(gEventManager)) {
        MarkHybridInspectionBelowThreshold(self, self + 0x138);
        if (IsHybridCropItem(Field<s32>(gRuntimeState, 0x3C))) {
            EnterHybridPlantState(self, 0x17);
        } else {
            EnterHybridPlantState(self, 0x19);
        }
    }
    return 0;
}

s32 FinishHybridCropAppraisalEvent(void* self) {
    if (MessageFinished(gEventManager)) {
        EnterHybridPlantState(self, 0x18);
    }
    return 0;
}

s32 FinishHybridInspectionItemReturn(void* self) {
    if (MessageFinished(gEventManager) && Field<s32>(self, 0xE0) == 0) {
        if (Field<s32>(gSaveGame, 0x11CC4) == 0) {
            Field<Rucksack>(gSaveGame, 0x50).Change(Field<s32>(self, 0x144), 1);
            EnterHybridPlantState(self, 0x1B);
        } else {
            EnterHybridPlantState(self, 9);
        }
    }
    return 0;
}
}
#endif
