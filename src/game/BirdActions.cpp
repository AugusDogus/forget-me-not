#include "game/BirdActions.h"
#include "game/BirdRecord.h"
#include "game/FrameEvents.h"
#include "game/Random.h"
#include "game/TextureBlocks.h"

using namespace BirdActions;

namespace {
enum Variant { Rooster, Hen, Chick, Duck, Duckling };
} // namespace

static inline u8 Ready(const BirdData* bird) {
    if (*gClock > bird->nextAction) {
        return 1;
    }
    return 0;
}

extern s32 birdDelayMin;
extern s32 birdDelayMax;

extern "C" {
s32 ChooseChickenState3Command(BirdData*);
s32 ChooseSickChickenCommand(BirdData*);
s32 ChooseCarriedChickenCommand(BirdData*);
s32 ChooseChickenState6Command(BirdData*);
s32 ChooseChickenState5Command(BirdData*);
s32 ChooseMovingChickenCommand(BirdData*);
s32 ChooseRoamingChickenCommand(BirdData*);
s32 ChooseChickenSpecialCommand(BirdData*);
s32 ChooseBirdState3CommandFromWeights(BirdData*, const CommandWeights*);
s32 ChooseSickBirdCommandFromWeights(BirdData*, const CommandWeights*);
s32 ChooseCarriedBirdCommandFromWeights(BirdData*, const CommandWeights*);
s32 ChooseBirdState6CommandFromWeights(BirdData*, const CommandWeights*);
s32 ChooseBirdState5CommandFromWeights(BirdData*, const CommandWeights*);
s32 ChooseMovingBirdCommandFromWeights(BirdData*, const CommandWeights*);
s32 ChooseRoamingBirdCommandFromWeights(BirdData*, const CommandWeights*);
s32 ChooseDuckSpecialCommand(BirdData*, const CommandWeights*);
}

static s32 chickenState6Stress = 7000;
static s32 chickenState5Stress = 7000;
static s32 chickenRoamingStress = 7000;
static s32 state6Stress = 7000;
static s32 state5Stress = 7000;
static s32 roamingStress = 7000;
static s32 specialStress = 7000;

static const f32 birdOrigin[3] = {0.0f, 0.0f, 0.0f};

// State numbers refer to the controller's tick handlers. Rows for expired deadlines and
// stress take priority over the three grade rows. The roll always uses a 1 to 100 scale,
// even when the weights in a row add up to a different total.
static const CommandWeights chickenState3[] = {
    {0, 0, 0, 70, 0, 0, 0, 0, 0, 0, 0, 0, 0, 30},
    {0, 0, 0, 40, 0, 0, 0, 0, 0, 0, 0, 0, 0, 60},
};

static const CommandWeights chickenSick[] = {
    {0, 0, 0, 0, 75, 0, 0, 0, 0, 0, 0, 0, 0, 25},
};

static const CommandWeights chickenState7Or9[] = {
    {0, 0, 0, 20, 0, 0, 0, 0, 0, 5, 20, 0, 50, 5},
    {0, 0, 0, 15, 0, 0, 0, 0, 0, 10, 25, 0, 35, 15},
    {0, 0, 0, 20, 0, 0, 0, 0, 0, 15, 20, 0, 25, 20},
    {0, 0, 0, 30, 0, 0, 0, 0, 0, 20, 15, 0, 15, 20},
};

static const CommandWeights chickenState6[] = {
    {5, 0, 5, 75, 0, 5, 5, 0, 5, 0, 0, 0, 0, 0},
    {5, 0, 5, 75, 0, 5, 5, 0, 5, 0, 0, 0, 0, 0},
    {35, 0, 10, 10, 0, 10, 10, 25, 0, 0, 0, 0, 0, 0},
    {30, 0, 10, 10, 0, 10, 20, 0, 20, 0, 0, 0, 0, 0},
    {20, 0, 15, 20, 0, 15, 15, 0, 15, 0, 0, 0, 0, 0},
    {15, 0, 15, 25, 0, 20, 15, 0, 10, 0, 0, 0, 0, 0},
};

static const CommandWeights chickenState5[] = {
    {35, 0, 0, 10, 0, 0, 0, 0, 0, 10, 10, 30, 5, 0},
    {30, 0, 0, 10, 0, 0, 0, 0, 0, 10, 20, 0, 20, 10},
    {25, 0, 0, 15, 0, 0, 0, 0, 0, 20, 15, 0, 15, 10},
    {25, 0, 0, 20, 0, 0, 0, 0, 0, 25, 10, 0, 10, 10},
};

static const CommandWeights chickenMoving[] = {
    {25, 5, 0, 60, 0, 0, 5, 0, 5, 0, 0, 0, 0, 0},
    {35, 5, 0, 50, 0, 0, 5, 0, 5, 0, 0, 0, 0, 0},
    {45, 25, 0, 0, 0, 0, 15, 0, 15, 0, 0, 0, 0, 0},
};

static const CommandWeights chickenRoaming[] = {
    {5, 0, 5, 75, 0, 5, 5, 0, 5, 0, 0, 0, 0, 0},
    {5, 0, 5, 75, 0, 5, 5, 0, 5, 0, 0, 0, 0, 0},
    {40, 0, 10, 5, 0, 10, 10, 25, 0, 0, 0, 0, 0, 0},
    {45, 0, 10, 5, 0, 10, 15, 0, 15, 0, 0, 0, 0, 0},
    {35, 0, 15, 15, 0, 15, 10, 0, 10, 0, 0, 0, 0, 0},
    {30, 0, 15, 20, 0, 20, 10, 0, 5, 0, 0, 0, 0, 0},
};

static const CommandWeights chickenSpecial[] = {
    {0, 0, 0, 40, 0, 0, 0, 0, 0, 15, 10, 0, 15, 20},
};

static const CommandWeights chickState3[] = {
    {0, 0, 0, 40, 0, 0, 0, 0, 0, 0, 0, 0, 0, 60},
};

static const CommandWeights chickSick[] = {
    {0, 0, 0, 75, 0, 0, 0, 0, 0, 0, 0, 0, 0, 25},
};

static const CommandWeights chickState7Or9[] = {
    {0, 0, 0, 30, 0, 0, 0, 0, 0, 0, 0, 50, 0, 20},
    {0, 0, 0, 40, 0, 0, 0, 0, 0, 0, 0, 40, 0, 20},
    {0, 0, 0, 50, 0, 0, 0, 0, 0, 0, 0, 30, 0, 20},
};

static const CommandWeights chickState6[] = {
    {5, 0, 5, 80, 0, 0, 10, 0, 0, 0, 0, 0, 0, 0},
    {45, 0, 15, 15, 0, 0, 25, 0, 0, 0, 0, 0, 0, 0},
    {35, 0, 20, 15, 0, 0, 30, 0, 0, 0, 0, 0, 0, 0},
    {30, 0, 20, 25, 0, 0, 25, 0, 0, 0, 0, 0, 0, 0},
    {25, 0, 20, 35, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0},
};

static const CommandWeights chickState5[] = {
    {45, 0, 0, 15, 0, 0, 0, 0, 0, 0, 35, 0, 0, 5},
    {35, 0, 0, 20, 0, 0, 0, 0, 0, 0, 35, 0, 0, 10},
    {30, 0, 0, 25, 0, 0, 0, 0, 0, 0, 25, 0, 0, 20},
    {25, 0, 0, 30, 0, 0, 0, 0, 0, 0, 20, 0, 0, 25},
};

static const CommandWeights chickMoving[] = {
    {35, 5, 0, 55, 0, 0, 5, 0, 0, 0, 0, 0, 0, 0},
    {45, 25, 0, 10, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0},
};

static const CommandWeights chickRoaming[] = {
    {5, 0, 5, 80, 0, 0, 10, 0, 0, 0, 0, 0, 0, 0},
    {50, 0, 15, 5, 0, 0, 30, 0, 0, 0, 0, 0, 0, 0},
    {60, 0, 10, 5, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0},
    {50, 0, 20, 15, 0, 0, 15, 0, 0, 0, 0, 0, 0, 0},
    {50, 0, 20, 20, 0, 0, 10, 0, 0, 0, 0, 0, 0, 0},
};

static const CommandWeights duckState3[] = {
    {0, 0, 0, 40, 0, 0, 0, 0, 0, 0, 0, 0, 0, 60},
};

static const CommandWeights duckSick[] = {
    {0, 0, 0, 0, 75, 0, 0, 0, 0, 0, 0, 0, 0, 25},
};

static const CommandWeights duckState7Or9[] = {
    {0, 0, 0, 15, 0, 0, 0, 0, 0, 10, 0, 0, 35, 15},
    {0, 0, 0, 20, 0, 0, 0, 0, 0, 15, 0, 0, 25, 20},
    {0, 0, 0, 30, 0, 0, 0, 0, 0, 20, 0, 0, 15, 20},
};

static const CommandWeights duckState6[] = {
    {5, 0, 5, 75, 0, 5, 5, 0, 5, 0, 0, 0, 0, 0},
    {35, 0, 10, 10, 0, 10, 15, 20, 0, 0, 0, 0, 0, 0},
    {30, 0, 10, 10, 0, 10, 20, 0, 20, 0, 0, 0, 0, 0},
    {20, 0, 15, 20, 0, 15, 15, 0, 15, 0, 0, 0, 0, 0},
    {15, 0, 15, 25, 0, 20, 15, 0, 10, 0, 0, 0, 0, 0},
};

static const CommandWeights duckState5[] = {
    {30, 0, 0, 10, 0, 0, 0, 0, 0, 15, 25, 0, 15, 5},
    {30, 0, 0, 10, 0, 0, 0, 0, 0, 10, 20, 0, 20, 10},
    {25, 0, 0, 15, 0, 0, 0, 0, 0, 15, 15, 0, 15, 15},
    {25, 0, 0, 20, 0, 0, 0, 0, 0, 20, 10, 0, 10, 15},
};

static const CommandWeights duckMoving[] = {
    {35, 5, 0, 50, 0, 0, 5, 0, 0, 0, 0, 0, 0, 5},
    {45, 25, 0, 0, 0, 0, 15, 0, 0, 0, 0, 0, 0, 15},
};

static const CommandWeights duckRoaming[] = {
    {5, 0, 5, 75, 0, 5, 5, 0, 5, 0, 0, 0, 0, 0},
    {40, 0, 10, 5, 0, 10, 15, 20, 0, 0, 0, 0, 0, 0},
    {45, 0, 10, 5, 0, 10, 15, 0, 15, 0, 0, 0, 0, 0},
    {35, 0, 15, 15, 0, 15, 10, 0, 10, 0, 0, 0, 0, 0},
    {30, 0, 15, 20, 0, 20, 10, 0, 5, 0, 0, 0, 0, 0},
};

static const CommandWeights duckSpecial[] = {
    {30, 0, 0, 10, 0, 0, 0, 0, 0, 15, 25, 0, 15, 5},
    {30, 0, 0, 10, 0, 0, 0, 0, 0, 10, 20, 0, 20, 10},
    {20, 0, 0, 15, 0, 0, 0, 0, 0, 15, 15, 0, 15, 10},
    {20, 0, 0, 25, 0, 0, 0, 0, 0, 25, 10, 0, 15, 10},
};

// Alternate duck rows, adjacent to the special table but unused by these selectors.
static const CommandWeights duckSpecialAlt[] = {
    {30, 0, 0, 10, 0, 0, 0, 0, 0, 15, 25, 0, 15, 5},
    {30, 0, 0, 10, 0, 0, 0, 0, 0, 10, 20, 0, 20, 10},
    {20, 0, 0, 15, 0, 0, 0, 0, 0, 15, 15, 0, 15, 10},
    {20, 0, 0, 25, 0, 0, 0, 0, 0, 25, 10, 0, 10, 10},
};

static const CommandWeights ducklingState3[] = {
    {0, 0, 0, 40, 0, 0, 0, 0, 0, 0, 0, 0, 0, 60},
};

static const CommandWeights ducklingSick[] = {
    {0, 0, 0, 75, 0, 0, 0, 0, 0, 0, 0, 0, 0, 25},
};

static const CommandWeights ducklingState7Or9[] = {
    {0, 0, 0, 30, 0, 0, 0, 0, 0, 0, 50, 0, 0, 20},
    {0, 0, 0, 40, 0, 0, 0, 0, 0, 0, 35, 0, 0, 25},
    {0, 0, 0, 50, 0, 0, 0, 0, 0, 0, 25, 0, 0, 25},
};

static const CommandWeights ducklingState6[] = {
    {5, 0, 5, 80, 0, 0, 10, 0, 0, 0, 0, 0, 0, 0},
    {35, 0, 20, 10, 0, 0, 35, 0, 0, 0, 0, 0, 0, 0},
    {45, 0, 25, 10, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0},
    {35, 0, 25, 20, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0},
    {25, 0, 25, 30, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0},
};

static const CommandWeights ducklingState5[] = {
    {45, 0, 0, 15, 0, 0, 0, 0, 0, 0, 35, 0, 0, 5},
    {45, 0, 0, 15, 0, 0, 0, 0, 0, 0, 25, 0, 0, 15},
    {30, 0, 0, 25, 0, 0, 0, 0, 0, 0, 25, 0, 0, 20},
    {25, 0, 0, 35, 0, 0, 0, 0, 0, 0, 20, 0, 0, 20},
};

static const CommandWeights ducklingMoving[] = {
    {35, 5, 0, 55, 0, 0, 5, 0, 0, 0, 0, 0, 0, 0},
    {50, 25, 0, 0, 0, 0, 25, 0, 0, 0, 0, 0, 0, 0},
};

static const CommandWeights ducklingRoaming[] = {
    {5, 0, 5, 80, 0, 0, 10, 0, 0, 0, 0, 0, 0, 0},
    {40, 0, 25, 5, 0, 0, 30, 0, 0, 0, 0, 0, 0, 0},
    {50, 0, 25, 5, 0, 0, 20, 0, 0, 0, 0, 0, 0, 0},
    {45, 0, 20, 20, 0, 0, 15, 0, 0, 0, 0, 0, 0, 0},
    {40, 0, 15, 30, 0, 0, 15, 0, 0, 0, 0, 0, 0, 0},
};

static const Action chickenActions[] = {
    {11, 3, 0xC9, 3},
    {12, 0, 0xCC, 3},
    {14, 1, 0xCA, 0},
    {12, 1, 0xCA, 0},
    {4, 0, 0xCB, 10},
    {5, 3, 0xCC, 3},
    {9, 3, 0xC9, 2},
    {19, 0, NoSound, 12},
    {14, 1, 0xCA, 0},
    {19, 0, 0xCC, 12},
    {14, 1, 0xCA, 0},
    {14, 1, 0xCA, 12},
    {11, 3, 0xC9, 3},
};

static const Action chickActions[] = {
    {12, 0, 0xC7, 3},
    {12, 0, 0xC7, 3},
    {12, 1, 0xC7, 0},
    {12, 0, 0xC7, 0},
    {4, 0, 0xC7, 10},
    {19, 0, 0xC7, 3},
    {19, 0, 0xC7, 3},
    {19, 0, NoSound, 12},
    {12, 1, 0xC7, 0},
    {19, 0, 0xC7, 12},
    {12, 1, 0xC7, 0},
    {12, 1, 0xC7, 12},
    {12, 0, 0xC7, 3},
};

static const Action duckActions[] = {
    {5, 3, 0xDD, 3},
    {12, 0, 0xDE, 3},
    {14, 1, 0xDD, 0},
    {12, 1, 0xDD, 0},
    {4, 0, 0xDD, 10},
    {19, 0, 0xDD, 3},
    {5, 3, 0xDD, 2},
    {19, 0, NoSound, 12},
    {14, 1, 0xDD, 0},
    {19, 0, 0xDE, 12},
    {14, 1, 0xDD, 0},
    {14, 1, 0xDD, 12},
    {5, 0, 0xDD, 3},
};

static const Action ducklingActions[] = {
    {12, 0, 0xC7, 3},
    {12, 0, 0xC7, 3},
    {12, 1, 0xC7, 0},
    {12, 0, 0xC7, 0},
    {4, 0, 0xC7, 10},
    {6, 0, 0xC7, 3},
    {6, 0, 0xC7, 2},
    {19, 0, NoSound, 12},
    {12, 1, 0xC7, 0},
    {19, 0, 0xC7, 12},
    {12, 1, 0xC7, 0},
    {12, 1, 0xC7, 12},
    {12, 3, 0xC7, 3},
};

static inline void Schedule(BirdData* self) {
    self->nextAction = *gClock;
    s32 minimum = birdDelayMin;
    s32 delay = minimum + NextRandom() % (birdDelayMax - minimum + 1);
    self->nextAction.AddMinutes(delay + 10);
}

template <s32 (*SelectChicken)(BirdData*), s32 (*SelectOther)(BirdData*, const CommandWeights*)>
static inline s32 SelectAction(BirdData* self, const CommandWeights* chick,
                               const CommandWeights* duck, const CommandWeights* duckling) {
    if (!Ready(self)) {
        return NoCommand;
    }
    Schedule(self);
    switch (self->variant) {
    case Rooster:
    case Hen:
        return SelectChicken(self);
    case Chick:
    default:
        return SelectOther(self, chick);
    case Duck:
        return SelectOther(self, duck);
    case Duckling:
        return SelectOther(self, duckling);
    }
}

static inline s32 Choose(const CommandWeights& weights) {
    return ChooseWeighted(weights, CommandCount);
}

template <int Row> static inline s32 ChooseGrade(BirdData* self, const CommandWeights* table) {
    switch (self->grade) {
    case 0:
    default:
        return Choose(table[Row]);
    case 1:
        return Choose(table[Row + 1]);
    case 2:
        return Choose(table[Row + 2]);
    }
}

extern "C" {
s32 TrySelectBirdState3Command(BirdData* self) {
    return SelectAction<ChooseChickenState3Command, ChooseBirdState3CommandFromWeights>(
        self, chickState3, duckState3, ducklingState3);
}

s32 TrySelectSickBirdCommand(BirdData* self) {
    return SelectAction<ChooseSickChickenCommand, ChooseSickBirdCommandFromWeights>(
        self, chickSick, duckSick, ducklingSick);
}

s32 TrySelectCarriedBirdCommand(BirdData* self) {
    return SelectAction<ChooseCarriedChickenCommand, ChooseCarriedBirdCommandFromWeights>(
        self, chickState7Or9, duckState7Or9, ducklingState7Or9);
}

s32 TrySelectBirdState6Command(BirdData* self) {
    return SelectAction<ChooseChickenState6Command, ChooseBirdState6CommandFromWeights>(
        self, chickState6, duckState6, ducklingState6);
}

s32 TrySelectBirdState5Command(BirdData* self) {
    return SelectAction<ChooseChickenState5Command, ChooseBirdState5CommandFromWeights>(
        self, chickState5, duckState5, ducklingState5);
}

s32 TrySelectMovingBirdCommand(BirdData* self) {
    return SelectAction<ChooseMovingChickenCommand, ChooseMovingBirdCommandFromWeights>(
        self, chickMoving, duckMoving, ducklingMoving);
}

s32 TrySelectRoamingBirdCommand(BirdData* self) {
    return SelectAction<ChooseRoamingChickenCommand, ChooseRoamingBirdCommandFromWeights>(
        self, chickRoaming, duckRoaming, ducklingRoaming);
}

s32 TrySelectSpecialBirdCommand(BirdData* self) {
    if (!Ready(self)) {
        return NoCommand;
    }
    Schedule(self);
    if (self->variant != Duck) {
        return ChooseChickenSpecialCommand(self);
    }
    return ChooseDuckSpecialCommand(self, duckSpecial);
}

s32 ChooseChickenState3Command(BirdData* self) {
    if (self->eggDeadline <= *gClock) {
        return Choose(chickenState3[0]);
    }
    return Choose(chickenState3[1]);
}

s32 ChooseSickChickenCommand(BirdData*) {
    return Choose(chickenSick[0]);
}

s32 ChooseCarriedChickenCommand(BirdData* self) {
    if (self->eggDeadline <= *gClock) {
        return Choose(chickenState7Or9[0]);
    }
    return ChooseGrade<1>(self, chickenState7Or9);
}

s32 ChooseChickenState6Command(BirdData* self) {
    if (self->eggDeadline <= *gClock) {
        return Choose(chickenState6[0]);
    }
    if (self->shortDeadline <= *gClock) {
        return Choose(chickenState6[1]);
    }
    if (self->stress.value >= chickenState6Stress) {
        return Choose(chickenState6[2]);
    }
    return ChooseGrade<3>(self, chickenState6);
}

s32 ChooseChickenState5Command(BirdData* self) {
    if (self->stress.value >= chickenState5Stress) {
        return Choose(chickenState5[0]);
    }
    return ChooseGrade<1>(self, chickenState5);
}

s32 ChooseMovingChickenCommand(BirdData* self) {
    if (self->eggDeadline <= *gClock) {
        return Choose(chickenMoving[0]);
    }
    if (self->shortDeadline <= *gClock) {
        return Choose(chickenMoving[1]);
    }
    return Choose(chickenMoving[2]);
}

s32 ChooseRoamingChickenCommand(BirdData* self) {
    if (self->eggDeadline <= *gClock) {
        return Choose(chickenRoaming[0]);
    }
    if (self->shortDeadline <= *gClock) {
        return Choose(chickenRoaming[1]);
    }
    if (self->stress.value >= chickenRoamingStress) {
        return Choose(chickenRoaming[2]);
    }
    return ChooseGrade<3>(self, chickenRoaming);
}

s32 ChooseChickenSpecialCommand(BirdData*) {
    return Choose(chickenSpecial[0]);
}

s32 ChooseBirdState3CommandFromWeights(BirdData*, const CommandWeights* weights) {
    return Choose(weights[0]);
}

s32 ChooseSickBirdCommandFromWeights(BirdData*, const CommandWeights* weights) {
    return Choose(weights[0]);
}

s32 ChooseCarriedBirdCommandFromWeights(BirdData* self, const CommandWeights* weights) {
    return ChooseGrade<0>(self, weights);
}

s32 ChooseBirdState6CommandFromWeights(BirdData* self, const CommandWeights* weights) {
    if (self->shortDeadline <= *gClock) {
        return Choose(weights[0]);
    }
    if (self->stress.value >= state6Stress) {
        return Choose(weights[1]);
    }
    return ChooseGrade<2>(self, weights);
}

s32 ChooseBirdState5CommandFromWeights(BirdData* self, const CommandWeights* weights) {
    if (self->stress.value >= state5Stress) {
        return Choose(weights[0]);
    }
    return ChooseGrade<1>(self, weights);
}

s32 ChooseMovingBirdCommandFromWeights(BirdData* self, const CommandWeights* weights) {
    if (self->shortDeadline <= *gClock) {
        return Choose(weights[0]);
    }
    return Choose(weights[1]);
}

s32 ChooseRoamingBirdCommandFromWeights(BirdData* self, const CommandWeights* weights) {
    if (self->shortDeadline <= *gClock) {
        return Choose(weights[0]);
    }
    if (self->stress.value >= roamingStress) {
        return Choose(weights[1]);
    }
    return ChooseGrade<2>(self, weights);
}

s32 ChooseDuckSpecialCommand(BirdData* self, const CommandWeights* weights) {
    if (self->stress.value >= specialStress) {
        return Choose(weights[0]);
    }
    return ChooseGrade<1>(self, weights);
}

void GetBirdAction(BirdData* self, Action* result, s32 index) {
    const Action* action;
    switch (self->variant) {
    default:
        action = &chickenActions[index];
        break;
    case Chick:
        action = &chickActions[index];
        break;
    case Duck:
        action = &duckActions[index];
        break;
    case Duckling:
        action = &ducklingActions[index];
        break;
    }
    result->motion = action->motion;
    result->mode = action->mode;
    result->sound = action->sound;
    result->effect = action->effect;
}

void MatureYoungBird(BirdData* self) {
    switch (self->variant) {
    default:
    case Chick:
        if (self->sex != 1) {
            self->variant = Rooster;
        } else {
            self->variant = Hen;
        }
        break;
    case Duckling:
        self->variant = Duck;
        break;
    }
}
}
