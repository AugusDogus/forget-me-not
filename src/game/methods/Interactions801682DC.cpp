#include "game/Field.h"
#include "game/FieldActor.h"
#include "game/State.h"

struct MapWorld;
struct TimedMotionStates;
struct MessageWindow;

struct InteractionTask : InteractableActor, Task {
    s32 item;
    s32 state;
};

extern "C" {
bool IsPointInFarm(MapWorld*, s32, const Vec*);
s32 TryOpenDialogueWindow(MessageWindow*, s32, s32, s32, s32, s32, s32, s32);
void BeginTimedDogMotion(TimedMotionStates*, s32, u32, u32);
s32 CanInteractWithDog(TimedMotionStates*);
u32 NextRandomWord();
extern const s32 lbl_80256A40[];
extern s32 lbl_803488F8;
extern MessageWindow* gDialogTask;
extern void* gSaveGame;
extern MapWorld* gMapWorldAlias;

void GetDogTargetId(TimedMotionStates* self, TargetId* target) {
    bool inFarm = IsPointInFarm(gMapWorldAlias, Field<s32>(gSaveGame, 0x2A290),
                                &Field<Vec>(gSaveGame, 0x29C78));
    if (static_cast<u8>(CanInteractWithDog(self)) == 0 || Field<u8>(self, 0x17C) == 1 || !inFarm) {
        target->kind = -1;
        target->index = 0x44;
        return;
    }
    target->kind = 0xB;
    target->index = 0x44;
}

s32 ChooseDogWanderSpeed(TimedMotionStates* self) {
    s32 roll = NextRandomWord() % (lbl_803488F8 + 1);
    if (roll < 70) {
        BeginTimedDogMotion(self, 14, 10, 20);
    } else if (roll < 90) {
        BeginTimedDogMotion(self, 15, 10, 20);
    } else {
        BeginTimedDogMotion(self, 16, 10, 20);
    }
    return 0;
}

s32 HandleInteractionDialogueEvent(InteractionTask* self, StateEvent* event) {
    if (event->kind != lbl_80256A40[self->state]) {
        return 3;
    }
    switch (self->state) {
    case 0:
        self->state = 1;
        break;
    case 1:
        TryOpenDialogueWindow(gDialogTask, 1, 0x33, self->item, -1, 0x70, 0, 0);
        self->state = 2;
        break;
    }
    return 0;
}
}
