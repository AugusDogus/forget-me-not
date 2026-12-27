#include "game/AnimalMovement.h"
#include "game/Field.h"
#include "game/GameTime.h"
#include "game/State.h"
#ifdef AWL_HOST
#include "game/FieldEvent.h"
#include "game/LivestockRecord.h"
typedef FieldEvent Signal;
typedef Livestock CowRecord;
typedef CowController LargeAnimal;
#else
typedef StateEvent Signal;
struct CowRecord {
    u8 field00[0x24];
    AnimalMovement movement;
    u8 field6C[0x11C - 0x6C];
    GameTime due;
    u8 field124[0x144 - 0x124];
    GameTime deadline;
};
struct AnimalAction;
struct LargeAnimal;
#endif
struct BirdActor;
struct DialogTask;

extern "C" {
u32 GetGameTimeTotalDays(const GameTime*);
void UnsetGameTime(GameTime*);
void AdvanceBirdState(BirdActor*);
void SetLargeAnimalState(LargeAnimal*, s32);
void PlayLargeAnimalAction(LargeAnimal*, const AnimalAction*);
void RecordCowMilking(CowRecord*);
s32 SelectCowCalvingMessage(CowRecord*);
#ifdef AWL_HOST
#include "game/DialoguePrompt.h"
#else
s32 TryOpenDialogueWindow(DialogTask*, s32, s32, s32, s32, s32, s32, s32);
#endif
extern DialogTask* gDialogTask;
extern GameTime* gClockAlias;

s32 AdvanceBirdActionWithDeferredReply(BirdActor* self, const Signal* event) {
    if (event->kind != 28) {
        return 3;
    }
    AdvanceBirdState(self);
    return 0;
}

s32 AdvanceBirdActionWithoutReply(BirdActor* self, const Signal* event) {
    if (event->kind != 28) {
        return 3;
    }
    AdvanceBirdState(self);
    return 1;
}

void PrepareCowForNightRest(CowRecord* cow) {
    UnsetGameTime(&cow->deadline);
    ResetAnimalMovement(&cow->movement);
}

#ifdef AWL_HOST
u32 GetCowPregnancyDays(const Livestock* cow) {
    return 32 + gClockAlias->TotalDays() - cow->pregnancy.TotalDays();
}
#else
u32 GetCowPregnancyDays(const CowRecord* cow) {
    const GameTime* clock = gClockAlias;
    u32 dueDay = GetGameTimeTotalDays(&cow->due);
    if (GetGameTimeTotalDays(clock) > dueDay) {
        u32 today = GetGameTimeTotalDays(clock);
        return (today - GetGameTimeTotalDays(&cow->due)) + 32;
    }
    dueDay = GetGameTimeTotalDays(&cow->due);
    return 32 - (dueDay - GetGameTimeTotalDays(clock));
}
#endif

#ifdef AWL_HOST
void PlayCowArrivalReaction(LargeAnimal* self) { PlayLargeAnimalAction(self, &self->action); }
void PlayCowMedicineReaction(LargeAnimal* self) { PlayLargeAnimalAction(self, &self->action); }
void BeginCowMilking(LargeAnimal* self) { RecordCowMilking(self->animal); }

s32 OpenCowCalvingDialogue(LargeAnimal* self) {
    self->result = SelectCowCalvingMessage(self->animal);
    if (self->result == -1) {
        return -1;
    }
    return TryOpenDialogueWindow(gDialogTask, 1, 0x33, self->result, -1, 0x70, 0, 0);
}

void ResumeCowAfterCalvingDialogue(LargeAnimal* self) { SetLargeAnimalState(self, self->previous); }
void PlayStoredCowResponse(LargeAnimal* self) { PlayLargeAnimalAction(self, &self->action); }
#else
void PlayCowArrivalReaction(LargeAnimal* self) {
    PlayLargeAnimalAction(self, &Field<AnimalAction>(self, 0x124));
}

void PlayCowMedicineReaction(LargeAnimal* self) {
    PlayLargeAnimalAction(self, &Field<AnimalAction>(self, 0x124));
}

void BeginCowMilking(LargeAnimal* self) {
    RecordCowMilking(Field<CowRecord*>(self, 0xD0));
}

s32 OpenCowCalvingDialogue(LargeAnimal* self) {
    DialogTask* dialog = gDialogTask;
    s32 result = SelectCowCalvingMessage(Field<CowRecord*>(self, 0xD0));
    Field<s32>(self, 0x134) = result;
    s32 message = Field<s32>(self, 0x134);
    if (message != -1) {
        result = TryOpenDialogueWindow(dialog, 1, 0x33, message, -1, 0x70, 0, 0);
    }
    return result;
}

void ResumeCowAfterCalvingDialogue(LargeAnimal* self) {
    SetLargeAnimalState(self, Field<s32>(self, 0x114));
}

void PlayStoredCowResponse(LargeAnimal* self) {
    PlayLargeAnimalAction(self, &Field<AnimalAction>(self, 0x124));
}
#endif
}
