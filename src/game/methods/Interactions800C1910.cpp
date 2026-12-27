#include "game/BirdRecord.h"
#include "game/LivestockRecord.h"

struct DialogTask;

extern "C" {
void PlayBirdActionMotion(AnimalDisplay*, s32, s32, bool, u8);
void SetBirdModelTextureFrame(AnimalDisplay*, s32, s32);
u8 IsBirdInFieldObstacles(BirdController*, s32, const Vec*);
s32 SelectNextCowStatusMessage(Livestock*, s32*);
#ifdef AWL_HOST
#include "game/DialoguePrompt.h"
#else
s32 TryOpenDialogueWindow(DialogTask*, s32, s32, s32, s32, s32, s32, s32);
#endif
void SetDialogueArgument(DialogTask*, s32, s32);
u32 NextRandomWord();
extern s32 lbl_8034759C;
extern s32 lbl_803475A0;
extern s32 lbl_803475A4;
extern s32 lbl_803475A8;
extern s32 lbl_803475AC;
extern s32 lbl_803475B0;
extern void* gDialogTask;

static inline void PlayMotion(BirdController* self, s32 motion) {
    s32 variant = self->animal->variant;
    PlayBirdActionMotion(self->display, variant, motion, self->animal->Sick(),
                         IsBirdInFieldObstacles(self, self->room, &self->position));
}

void PlayBirdMovementAction(BirdController* self, s32 motion) {
    PlayMotion(self, motion);
}

void StartBirdNightRestMotion(BirdController* self) {
    SetBirdModelTextureFrame(self->display, self->animal->variant, 4);
    PlayMotion(self, 3);
}

void PlayBirdRestAction(BirdController* self) {
    SetBirdModelTextureFrame(self->display, self->animal->variant, 4);
    PlayMotion(self, 3);
}

void PlayBirdArrivalMotion(BirdController* self) {
    SetBirdModelTextureFrame(self->display, self->animal->variant, 0);
    PlayMotion(self, 4);
}

void StartStationaryBirdMotion(BirdController* self, s32 motion) {
    if (motion == 0x13) {
        motion = 2;
    }
    PlayMotion(self, motion);
}

void StartBirdIdleMotion(BirdController* self) {
    SetBirdModelTextureFrame(self->display, self->animal->variant, 0);
    PlayMotion(self, 0);
}

void StartCarriedBirdMotion(BirdController* self, s32 motion) {
    if (motion == 0x13) {
        motion = 2;
    }
    PlayMotion(self, motion);
}

void StartCarriedBirdNightRestMotion(BirdController* self) {
    SetBirdModelTextureFrame(self->display, self->animal->variant, 4);
    PlayMotion(self, 3);
}

void PlayCarriedBirdRestAction(BirdController* self) {
    SetBirdModelTextureFrame(self->display, self->animal->variant, 4);
    PlayMotion(self, 3);
}

void PrepareBirdItemReaction(BirdController* self) {
    PlayMotion(self, 0);
}

void PlayBirdHandFeedingMotion(BirdController* self) {
    PlayMotion(self, 4);
}

void RollLivestockHunger(Livestock* self) {
    if (self->movement.mode != 4 && self->hungry != 1) {
        s32 minimum;
        s32 feed = self->feed.value;
        u32 chance;
        if (feed <= lbl_8034759C) {
            chance = 100;
        } else if (feed <= lbl_803475A0) {
            chance = 3;
        } else if (feed <= lbl_803475A4) {
            chance = 2;
        } else if (feed <= lbl_803475A8) {
            chance = 1;
        } else {
            chance = 0;
        }
        minimum = lbl_803475AC;
        u32 roll = minimum + NextRandomWord() % (lbl_803475B0 - minimum + 1);
        if (roll <= chance) {
            self->hungry = 1;
        }
    }
}

u8 RollCowApproach(const Livestock*, s32 score) {
    u32 chance;
    if (score <= 30) {
        chance = 5;
    } else if (score <= 55) {
        chance = 8;
    } else if (score <= 75) {
        chance = 12;
    } else {
        chance = 20;
    }
    u8 selected = NextRandomWord() % 100 < chance;
    return selected;
}

u8 RollCowAvoidance(const Livestock*, s32 score) {
    u32 chance;
    if (score <= 20) {
        chance = 5;
    } else if (score <= 45) {
        chance = 8;
    } else if (score <= 65) {
        chance = 12;
    } else {
        chance = 20;
    }
    u8 selected = NextRandomWord() % 100 < chance;
    return selected;
}

void OpenNextCowStatusMessage(CowController* self) {
    DialogTask* dialog = static_cast<DialogTask*>(gDialogTask);
    SetDialogueArgument(dialog, 0, self->animal->id - 49);
    s32 message = SelectNextCowStatusMessage(self->animal, &self->result);
    if (message != -1) {
        TryOpenDialogueWindow(dialog, 1, 0x33, message, -1, 0x70, 0, 0);
    }
}
}
