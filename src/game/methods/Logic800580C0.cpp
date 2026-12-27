#include "game/ProductQueue.h"
#include "game/ResidentInteractions.h"
#include "dolphin/types.h"
#include "game/Field.h"
#include "game/RoomActors.h"
#include "game/PackedArray.h"
#include "game/FrameEvents.h"
#include "game/Directions.h"
#include "game/VectorMath.h"
#include "game/IdMapController.h"
#ifdef AWL_HOST
#include "game/ResidentSlot.h"
#include "game/SaveGame.h"
#endif

extern "C" {
s32 DequeueLivestockProduct(ProductQueue* queue) {
    s32 value;
    if (queue->head == queue->tail) {
        value = 0;
    } else {
        value = queue->values[queue->head];
        queue->head = (queue->head + 1) % ProductQueue::Capacity;
    }
    return value;
}

s32 PeekLivestockProduct(const ProductQueue* queue) {
    if (queue->head == queue->tail) {
        return 0;
    }
    return queue->values[queue->head];
}
}

void ProductQueue::Clear() {
    for (int i = 0; i < Capacity; ++i) {
        values[i] = 0;
    }
    tail = 0;
    head = 0;
}

extern "C" {
void* GetActiveResidentDisplay(void*);
void* AssignResidentMotionMode(void*, void*);
void PlayResidentVisualMotion(void*, s32, s32, s32, s32, s32);
#ifdef AWL_HOST
void PlayBaseResidentStateMotionAtSpeed(void*, s32, s32, s32, s32, s32, f32);
#else
void PlayBaseResidentStateMotionAtSpeed(void*, s32, s32, s32, s32, f32, s32);
#endif
void PlayIndexedActorMotion(void*, s32, s32, s32);
void PlayIndexedActorMotionAtSpeed(void*, s32, s32, s32, f32);
void SetActorDisplayExpression(void*, s32);

#ifdef AWL_HOST
void ApplyResidentMotionMode(Resident* self, const ResidentPlaybackMode& command, s32) {
    static_cast<ResidentPlaybackMode&>(*self) = command;
    ResidentSlot* actor = static_cast<ResidentSlot*>(GetActiveResidentDisplay(self));
    if (!actor) {
        return;
    }
    switch (command.mode) {
    case 1:
        PlayResidentVisualMotion(actor, self->id, command.variant, command.flags, 0, self->state);
        break;
    case 2:
        PlayIndexedActorMotion(actor, self->id, actor->variant, command.variant);
        break;
    case 3:
        PlayBaseResidentStateMotionAtSpeed(actor, self->id, command.variant, command.flags, 0,
                                           self->state, command.time);
        break;
    case 4:
        PlayIndexedActorMotionAtSpeed(actor, self->id, actor->variant, command.variant, command.time);
        break;
    }
    SetActorDisplayExpression(actor, command.flags);
}
#else
void ApplyResidentMotionMode(Resident* self, s32* command) {
    AssignResidentMotionMode(&self->mode, command);
    void* actor = GetActiveResidentDisplay(self);
    if (actor != NULL) {
        switch (*command) {
        case 1:
            PlayResidentVisualMotion(actor, self->id, self->variant, Field<s32>(self, 0x12C), 0, self->state);
            break;
        case 2:
            PlayIndexedActorMotion(actor, self->id, Field<s32>(actor, 8), self->variant);
            break;
        case 3:
            PlayBaseResidentStateMotionAtSpeed(actor, self->id, self->variant, Field<s32>(self, 0x12C), 0,
                        Field<f32>(self, 0x128), self->state);
            break;
        case 4:
            PlayIndexedActorMotionAtSpeed(actor, self->id, Field<s32>(actor, 8), self->variant,
                        Field<f32>(self, 0x128));
            break;
        }
        SetActorDisplayExpression(actor, Field<s32>(self, 0x12C));
    }
}
#endif
}

static inline s32 ResidentVariant(const Resident* resident) {
    bool ignoreVariant = resident->mode == 1 || resident->mode == 3;
    return !ignoreVariant ? resident->variant : -1;
}

extern "C" {
s32 GetResidentModelVariant(Resident*);

bool CanPlayResidentSpeechMotion(Resident* resident) {
#ifdef AWL_HOST
    if (resident->flags.Get(1)) {
#else
    if (Field<PackedArray>(resident, 0x15C).Get(1) != 0) {
#endif
        if (GetResidentModelVariant(resident) != -1) {
            return true;
        }
        if (resident->state == 6) {
            return true;
        }
        return static_cast<u8>(resident->state == 7);
    }
    return ResidentVariant(resident) == -1;
}

bool CanUseResidentDialogueActions(Resident* resident) {
#ifdef AWL_HOST
    if (resident->flags.Get(1)) {
#else
    if (Field<PackedArray>(resident, 0x15C).Get(1) != 0) {
#endif
        return static_cast<u8>(GetResidentModelVariant(resident) == 10);
    }
    return ResidentVariant(resident) == -1;
}

bool IsMotionStepHeld(void*);
bool IsMotionSequenceComplete(void*);

bool IsResidentMotionFinishedOrHeld(void* self) {
#ifdef AWL_HOST
    ResidentSlot* actor = static_cast<ResidentSlot*>(GetActiveResidentDisplay(self));
    if (actor) {
        return IsMotionSequenceComplete(&actor->playback) || IsMotionStepHeld(&actor->playback);
    }
#else
    u8* actor = static_cast<u8*>(GetActiveResidentDisplay(self));
    if (actor != NULL) {
        return IsMotionSequenceComplete(actor + 0x54) || IsMotionStepHeld(actor + 0x54);
    }
#endif
    return false;
}
}

struct ResidentProfile {
    ResidentProfile(s32 id);

    virtual ~ResidentProfile() {}

    u32 Score() const;

    s32 id;
    const u8* data;
};

extern "C" {
bool IsResidentActivityScoreHigh(const Resident* self) {
    ResidentProfile profile(self->id);
    return profile.Score() >= 70;
}

bool IsResidentActivityScoreLow(const Resident* self) {
    ResidentProfile profile(self->id);
    return profile.Score() <= 30;
}

#ifdef AWL_HOST
u32 SetInteractiveChildHoldTicks(Resident*, u32 value) {
    roomActors->childHoldTicks = value;
    return value;
}

u32 SetHeldChildStickUpCount(Resident*, u32 value) {
    roomActors->stickUpCount = value;
    return value;
}

u32 SetHeldChildYButtonCount(Resident*, u32 value) {
    roomActors->yButtonCount = value;
    return value;
}

u32 SetHeldChildXButtonCount(Resident*, u32 value) {
    roomActors->xButtonCount = value;
    return value;
}

u32 SetChildCarryTicks(Resident*, u32 value) {
    roomActors->childCarryTicks = value;
    return value;
}
#else
u32 SetInteractiveChildHoldTicks(Resident*, u32 value) {
    RoomActors* actors = roomActors;
    Field<u32>(actors, 0x90) = value;
    return Field<u32>(actors, 0x90);
}

u32 SetHeldChildStickUpCount(Resident*, u32 value) {
    RoomActors* actors = roomActors;
    Field<u32>(actors, 0x94) = value;
    return Field<u32>(actors, 0x94);
}

u32 SetHeldChildYButtonCount(Resident*, u32 value) {
    RoomActors* actors = roomActors;
    Field<u32>(actors, 0x98) = value;
    return Field<u32>(actors, 0x98);
}

u32 SetHeldChildXButtonCount(Resident*, u32 value) {
    RoomActors* actors = roomActors;
    Field<u32>(actors, 0x9C) = value;
    return Field<u32>(actors, 0x9C);
}

u32 SetChildCarryTicks(Resident*, u32 value) {
    RoomActors* actors = roomActors;
    Field<u32>(actors, 0xA0) = value;
    return Field<u32>(actors, 0xA0);
}
#endif
}

#ifndef AWL_HOST
extern void* gSaveGame;
#endif

extern "C" s32 GetPairedActionProfileIndex(s32 actor) {
    if (actor == 1) {
#ifdef AWL_HOST
        s32 spouse = gSaveGame->spouse;
#else
        s32 spouse = Field<s32>(gSaveGame, 0x27E54);
#endif
        s32 row = spouse != 4 ? (spouse == 3 ? 1 : 0) : 2;
        return childActionProfiles[row][gClock->Chapter()];
    }
    return 0;
}

extern "C" {
#ifdef AWL_HOST
bool IsResidentLookAtSettled(const Resident* self) {
    return self->gaze.state == 2 || self->gaze.state == 0;
}

void EndResidentLookAt(Resident* self) {
    if (self->gaze.state != 0) {
        self->gaze.target = origin;
        self->gaze.state = 3;
    }
}
#else
bool IsResidentLookAtSettled(const void* self) {
    s32 state = Field<s32>(self, 0x134);
    return state == 2 || state == 0;
}

void EndResidentLookAt(void* self) {
    if (Field<s32>(self, 0x134) != 0) {
        CopyVector(&Field<Vec>(self, 0x138), &origin);
        Field<s32>(self, 0x134) = 3;
    }
}
#endif
}

#ifdef AWL_HOST
extern "C" void ReleaseResidentMapKey(Resident* self) {
    if (self->history < IdHistory::Capacity) {
        AwlResidentMapHistory().Remove(self->history);
        self->history = IdHistory::Capacity;
    }
}
#else
extern "C" void ReleaseResidentMapKey(void* self) {
    u32& index = Field<u32>(self, 0x14C);
    IdHistory& history = Field<IdHistory>(roomActors, 0x100);
    if (index != IdHistory::Capacity) {
        history.Remove(index);
        index = IdHistory::Capacity;
    }
}
#endif

extern "C" {
u32 GetLowMoodMovementResponse(const u32* flags) {
    u32 value = (*flags >> 10) & 3;
    if (!((*flags >> 28) & 1)) {
        value = 3;
    }
    return value;
}

u32 GetNormalMoodMovementResponse(const u32* flags) {
    u32 value = (*flags >> 12) & 3;
    if (!((*flags >> 28) & 1)) {
        value = 3;
    }
    return value;
}

u32 GetHighMoodMovementResponse(const u32* flags) {
    u32 value = (*flags >> 14) & 3;
    if (!((*flags >> 28) & 1)) {
        value = 3;
    }
    return value;
}

u32 GetChildMotionStatType(const u32* flags) {
    u32 value = (*flags >> 18) & 7;
    if (!((*flags >> 28) & 1)) {
        value = 0;
    }
    return value;
}
}
