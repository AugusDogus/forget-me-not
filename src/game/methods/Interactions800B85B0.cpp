#include "dolphin/mtx.h"
#include "game/Field.h"
#include "game/Virtual.h"

struct AnimalData {
    s32 kind;
    s32 subtype;
    s32 id;
};

struct AnimalController;

extern "C" {
void SetCompanionState(AnimalController*, s32);
void ApplyCompanionMotionCommand(AnimalController*, s32);
bool TryStartGoatFollow(AnimalData*, s32 room, const Vec* position);
bool TryStartSheepFollowOrChase(AnimalData*, bool* chase, s32 room, const Vec* position);
s32 ChooseCompanionRestMotion(AnimalData*);
s32 ChooseCompanionStandingMotion(AnimalData*);
s32 ChooseCompanionPostRestMotion(AnimalData*);
s32 NextCompanionDialogueMessage(AnimalData*, s32* phase);
bool TryOpenDialogueWindow(void*, s32, s32, u32, s32, s32, u8, void (*)(u32));
void SetDialogueArgument(void*, s32, s32);
extern struct DialogTask* gDialogTask;

static inline void FollowOrPlayMotion(AnimalController* self, u32 flags, s32 (*choose)(AnimalData*)) {
    bool changed = false;
    if (flags & 4) {
        AnimalData* animal = Field<AnimalData*>(self, 0xD0);
        if (animal->kind == 24) {
            bool chase;
            changed = TryStartSheepFollowOrChase(animal, &chase, Field<s32>(self, 0x64),
                                                &Field<Vec>(self, 0x4C));
            if (chase) {
                SetCompanionState(self, 9);
                return;
            }
        } else {
            changed = TryStartGoatFollow(animal, Field<s32>(self, 0x64), &Field<Vec>(self, 0x4C));
        }
    }
    if (changed) {
        SetCompanionState(self, 0);
        return;
    }
    ApplyCompanionMotionCommand(self, choose(Field<AnimalData*>(self, 0xD0)));
}

void UpdateCompanionStanding(AnimalController* self, u32 flags) {
    FollowOrPlayMotion(self, flags, ChooseCompanionStandingMotion);
}

void UpdateCompanionPostRest(AnimalController* self, u32 flags) {
    if (Field<Method0<0x20, 8, u8>*>(self, 0xD0)->Invoke()) {
        ApplyCompanionMotionCommand(self, ChooseCompanionRestMotion(Field<AnimalData*>(self, 0xD0)));
        return;
    }
    FollowOrPlayMotion(self, flags, ChooseCompanionPostRestMotion);
}

void OpenCompanionDialogueMessage(AnimalController* self) {
    void* dialog = gDialogTask;
    s32 actor = Field<AnimalData*>(self, 0xD0)->id;
    SetDialogueArgument(dialog, 0, actor - 49);
    s32 message = NextCompanionDialogueMessage(Field<AnimalData*>(self, 0xD0), &Field<s32>(self, 0x134));
    if (message != -1) {
        TryOpenDialogueWindow(dialog, 1, 0x33, message, -1, 0x70, 0, NULL);
    }
}
}
