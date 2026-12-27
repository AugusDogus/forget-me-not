#include "dolphin/mtx.h"
#include "game/Field.h"
#include "game/Virtual.h"

#ifdef AWL_HOST
#include "game/BirdRecord.h"
#else
struct CompanionData {
    s32 kind;
    s32 subtype;
    s32 id;
};

struct CompanionController;
#endif

extern "C" {
void SetCompanionState(CompanionController*, s32);
void ApplyCompanionMotionCommand(CompanionController*, s32);
bool TryStartGoatFollow(CompanionData*, s32 room, const Vec* position);
bool TryStartSheepFollowOrChase(CompanionData*, bool* chase, s32 room, const Vec* position);
s32 ChooseCompanionRestMotion(CompanionData*);
s32 ChooseCompanionStandingMotion(CompanionData*);
s32 ChooseCompanionPostRestMotion(CompanionData*);
s32 NextCompanionDialogueMessage(CompanionData*, s32* phase);
bool TryOpenDialogueWindow(void*, s32, s32, u32, s32, s32, u8, void (*)(u32));
void SetDialogueArgument(void*, s32, s32);
extern struct DialogTask* gDialogTask;

#ifdef AWL_HOST
static inline void FollowOrPlayMotion(CompanionController* self, u32 flags, s32 (*choose)(CompanionData*)) {
    CompanionData* animal = self->animal;
    if (flags & 4) {
        bool chase = false;
        bool follow = animal->kind == 24
                          ? TryStartSheepFollowOrChase(animal, &chase, self->room, &self->position)
                          : TryStartGoatFollow(animal, self->room, &self->position);
        if (chase || follow) {
            SetCompanionState(self, chase ? 9 : 0);
            return;
        }
    }
    ApplyCompanionMotionCommand(self, choose(animal));
}
#else
static inline void FollowOrPlayMotion(CompanionController* self, u32 flags, s32 (*choose)(CompanionData*)) {
    bool changed = false;
    if (flags & 4) {
        CompanionData* animal = Field<CompanionData*>(self, 0xD0);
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
    ApplyCompanionMotionCommand(self, choose(Field<CompanionData*>(self, 0xD0)));
}
#endif

void UpdateCompanionStanding(CompanionController* self, u32 flags) {
    FollowOrPlayMotion(self, flags, ChooseCompanionStandingMotion);
}

void UpdateCompanionPostRest(CompanionController* self, u32 flags) {
#ifdef AWL_HOST
    if (self->animal->Sick()) {
        ApplyCompanionMotionCommand(self, ChooseCompanionRestMotion(self->animal));
#else
    if (Field<Method0<0x20, 8, u8>*>(self, 0xD0)->Invoke()) {
        ApplyCompanionMotionCommand(self, ChooseCompanionRestMotion(Field<CompanionData*>(self, 0xD0)));
#endif
        return;
    }
    FollowOrPlayMotion(self, flags, ChooseCompanionPostRestMotion);
}

void OpenCompanionDialogueMessage(CompanionController* self) {
    void* dialog = gDialogTask;
#ifdef AWL_HOST
    SetDialogueArgument(dialog, 0, self->animal->id - 49);
    s32 message = NextCompanionDialogueMessage(self->animal, &self->dialogueStep);
#else
    s32 actor = Field<CompanionData*>(self, 0xD0)->id;
    SetDialogueArgument(dialog, 0, actor - 49);
    s32 message = NextCompanionDialogueMessage(Field<CompanionData*>(self, 0xD0), &Field<s32>(self, 0x134));
#endif
    if (message != -1) {
        TryOpenDialogueWindow(dialog, 1, 0x33, message, -1, 0x70, 0, NULL);
    }
}
}
