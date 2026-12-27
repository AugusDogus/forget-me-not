#include "game/Field.h"
#include "game/State.h"
#include "game/states/GuideStates.h"
#include "game/states/States8008932C.h"
#include "game/states/States8008A3D8.h"
#include "game/states/States8008B098.h"

typedef StateObject<0x214> EventActorStates;
struct DialogTask;
struct ResidentSlot;
struct ResidentPlayback;

struct ItemMessage : StateEvent {
    void* data;
    s32 item;
};

extern "C" {
bool IsMotionSequenceComplete(ResidentPlayback*);
extern StateEntry<EventActorStates, 4> lbl_802AADF8[];
extern DialogTask* gDialogTask;
extern void* gSaveGame;

s32 EnterEventActorState(EventActorStates* self, s32 state) {
    self->state = state;
    return (self->*lbl_802AADF8[self->state].enter)();
}

s32 PollEventActorTurnCompletion(EventActorStates* self) {
    bool complete;
    if (Field<f32>(self, 0x210) == 0.0f) {
        complete = true;
    } else {
        complete = Field<f32>(self, 0x20C) == Field<f32>(self, 0x1F8);
    }
    if (complete) {
        self->state = 1;
        (self->*lbl_802AADF8[self->state].enter)();
    }
    return 0;
}

s32 PollEventActorClipCompletion(EventActorStates* self) {
    if (Field<u8>(self, 0xF0) == 0) {
        ResidentSlot* actor = Field<ResidentSlot*>(self, 0xD4);
        if (IsMotionSequenceComplete(&Field<ResidentPlayback>(actor, 0x54))) {
            EnterEventActorState(self, 1);
        }
    }
    return 0;
}

s32 EnterFieldCameraState(GuideStates* self, s32 state) {
    self->state = state;
    return (self->*guideStatesTable[self->state].enter)();
}

s32 TickWaterSourceActor(States8008932C* self, StateEvent* event) {
    return (self->*states8008932CTable[self->state].handlers[0])(event);
}

s32 BeginWaterSourceUpdate(States8008932C* self, StateEvent* event) {
    return (self->*states8008932CTable[self->state].handlers[1])(event);
}

s32 EndWaterSourceUpdate(States8008932C* self, StateEvent* event) {
    return (self->*states8008932CTable[self->state].handlers[2])(event);
}

s32 EnterFieldActor77State(States8008932C* self, s32 state) {
    self->state = state;
    return (self->*states8008932CTable[self->state].enter)();
}

s32 ReceiveWaterSourceMessage(States8008932C* self, StateEvent* event) {
    return (self->*states8008932CTable[self->state].handlers[3])(event);
}

s32 PollWaterSourceDialogue(States8008932C* self, StateEvent*) {
    if (Field<s32>(gDialogTask, 0x48) != 0) {
        return 0;
    }
    EnterFieldActor77State(self, 3);
    return 0;
}

s32 HandleWaterSourceCheckSignal(States8008932C* self, StateEvent* event) {
    if (event->kind != 0x1C) {
        return 3;
    }
    EnterFieldActor77State(self, 2);
    return 0;
}

s32 FinishWateringCanRefill(States8008932C* self, StateEvent* event) {
    if (event->kind != 0x1C) {
        return 3;
    }
    EnterFieldActor77State(self, 0);
    return 1;
}

s32 BeginPetFoodUpdate(States8008A3D8* self, StateEvent* event) {
    return (self->*states8008A3D8Table[self->state].handlers[1])(event);
}

s32 EndPetFoodUpdate(States8008A3D8* self, StateEvent* event) {
    return (self->*states8008A3D8Table[self->state].handlers[2])(event);
}

s32 EnterFieldActor78State(States8008A3D8* self, s32 state) {
    self->state = state;
    return (self->*states8008A3D8Table[self->state].enter)();
}

s32 ReceivePetFoodMessage(States8008A3D8* self, StateEvent* event) {
    return (self->*states8008A3D8Table[self->state].handlers[3])(event);
}

s32 WaitForPetFoodDialogue(States8008A3D8* self, StateEvent*) {
    if (Field<s32>(gDialogTask, 0x48) != 0) {
        return 0;
    }
    EnterFieldActor78State(self, 3);
    return 0;
}

s32 HandlePetFoodInteraction(States8008A3D8* self, StateEvent* event) {
    switch (event->kind) {
    case 10:
        EnterFieldActor78State(self, 1);
        return 0;
    case 2:
        Field<s32>(gSaveGame, 0x29A68) = static_cast<ItemMessage*>(event)->item;
        EnterFieldActor78State(self, 4);
        return 0;
    case 21:
        EnterFieldActor78State(self, 5);
        return 0;
    default:
        return 3;
    }
}

s32 HandlePetFoodDialogueRequest(States8008A3D8* self, StateEvent* event) {
    if (event->kind != 0x1C) {
        return 3;
    }
    EnterFieldActor78State(self, 2);
    return 0;
}

s32 FinishPetFoodChange(States8008A3D8* self, StateEvent* event) {
    if (event->kind != 0x1C) {
        return 3;
    }
    EnterFieldActor78State(self, 0);
    return 1;
}

s32 BeginCalfFeedUpdate(States8008B098* self, StateEvent* event) {
    return (self->*states8008B098Table[self->state].handlers[1])(event);
}

s32 EndCalfFeedUpdate(States8008B098* self, StateEvent* event) {
    return (self->*states8008B098Table[self->state].handlers[2])(event);
}

s32 EnterFieldActor79State(States8008B098* self, s32 state) {
    self->state = state;
    return (self->*states8008B098Table[self->state].enter)();
}

s32 ReceiveCalfFeedMessage(States8008B098* self, StateEvent* event) {
    return (self->*states8008B098Table[self->state].handlers[3])(event);
}
}
