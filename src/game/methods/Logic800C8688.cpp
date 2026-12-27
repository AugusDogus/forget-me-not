#include "game/AnimalMovement.h"
#include "game/ActorSpeed.h"
#include "game/Directions.h"
#include "game/FrameEvents.h"
#include "game/Item.h"
#include "game/Task.h"
#include "game/Random.h"
#include "game/LivestockRecord.h"

extern "C" {
extern s32 livestockAnnoyanceAffectionLoss;
extern s32 livestockRefusalAffectionLoss;
extern s32 lbl_80347554;
extern s32 lbl_80347558;
extern s32 lbl_8034755C;
extern s32 lbl_80347560;
extern s32 lbl_80347564;
extern s32 lbl_80347568;
extern s32 lbl_8034756C;
extern s32 lbl_80347570;
extern s32 lbl_80347574;
extern s32 lbl_80347578;
extern s32 lbl_8034757C;
extern s32 lbl_80347580;
extern s32 lbl_80347584;
extern s32 lbl_80347588;
extern s32 lbl_8034758C;
extern s32 lbl_80347590;
extern s32 lbl_80347594;
extern s32 lbl_80347598;
extern s32 lbl_803475B4;
extern s32 lbl_803475B8;
extern s32 lbl_803475BC;
extern s32 lbl_803475C0;
extern s32 lbl_803475C4;
extern s32 lbl_80347680;
extern s32 lbl_80347684;
extern s32 lbl_80347688;
extern s32 lbl_8034768C;
extern s32 lbl_80347690;
extern s32 lbl_80347694;
extern s32 lbl_80347698;
extern s32 lbl_8034769C;
extern s32 lbl_803476A0;
extern f32 lbl_803476C4;
extern const u8 lbl_80250F2C[][7];
void SetCowResponseFromTable(Livestock*, LivestockAction*, s32);
s32 GetAnimalItemReaction(const ItemInfo**, s32);
s32 GetSeasonalMilkYieldRate(Livestock*);
s32 GetCowLactationYield(Livestock*);
u8 IsGameTimeUnset(const GameTime*);

static inline s32 Roll(s32 minimum, const s32& maximum) {
    return minimum + NextRandom() % (maximum - minimum + 1);
}

static inline void React(Livestock* self, LivestockAction* action, s32 response) {
    if (response == 4) {
        if (!self->illness.Empty()) {
            response = 2;
        } else {
            response = 0;
        }
    }
    SetCowResponseFromTable(self, action, 0);
    action->sound = 0xD2;
    switch (response) {
    default:
    case 0:
        if (self->annoyances.Full()) {
            action->sound = 0xD2;
        } else {
            action->mode = 2;
            action->effect = 3;
            self->affection.Subtract(livestockAnnoyanceAffectionLoss);
            self->annoyances.Increment();
        }
        break;
    case 1:
        action->motion = 22;
        action->mode = 2;
        break;
    case 2:
        action->motion = 24;
        action->mode = 2;
        action->effect = 3;
        self->affection.Subtract(livestockRefusalAffectionLoss);
        self->annoyances.Increment();
        break;
    }
}

void ApplyLivestockItemReaction(Livestock* self, LivestockAction* action, s32 id) {
    const ItemInfo* item = itemTable;
    item = &itemTable[id];
    SetCowResponseFromTable(self, action, 0);
    switch (GetAnimalItemReaction(&item, 0)) {
    default:
    case 2:
        action->Set(29, 5, 0xD1, 10);
        break;
    case 1:
        React(self, action, 0);
        self->affection.Subtract(lbl_80347554);
        break;
    case 3:
        action->Set(32, 3, 0xD1);
        self->stress.Add(lbl_80347558);
        break;
    case 0:
    case 4:
        break;
    }
}

void ScheduleLivestockRestDeadlines(Livestock* self) {
    u32 first;
    u32 second;
    if (!self->fed) {
        if (Roll(lbl_8034755C, lbl_80347560) <= 2) {
            first = 0;
        } else {
            first = Roll(lbl_80347564, lbl_80347568);
        }
    } else {
        if (Roll(lbl_8034756C, lbl_80347570) >= 2) {
            first = Roll(lbl_80347574, lbl_80347578);
        } else {
            first = 0;
        }
    }
    if (first >= 30) {
        if (Roll(lbl_8034757C, lbl_80347580) <= 2) {
            second = 0;
        } else {
            second = Roll(lbl_80347584, lbl_80347588);
        }
    } else {
        if (Roll(lbl_8034758C, lbl_80347590) >= 5) {
            second = Roll(lbl_80347594, lbl_80347598);
        } else {
            second = 0;
        }
    }
    GameClock* clock = gClock;
    self->deadline = *clock;
    self->deadline.AddMinutes(first);
    self->wakeTime = *clock;
    self->wakeTime.AddMinutes(second + 420);
}

void ApplyLivestockMeal(Livestock* self, s32 kind) {
    if (kind != 4) {
        self->stress.Subtract(lbl_803475B4);
        self->hungry = 0;
        self->field172 = 0;
        self->fed = 1;
        self->feed.Fill();
        self->stamina.Add(lbl_803475B8);
    } else {
        if (self->treats.Full()) {
            self->health.Subtract(Roll(lbl_803475BC, lbl_803475C0));
        }
        self->treats.Increment();
        self->stamina.Add(lbl_803475C4);
    }
}

void ApplyLivestockAnnoyancePenalty(Livestock* self, LivestockAction* action) {
    SetCowResponseFromTable(self, action, 0);
    if (!self->annoyances.Full()) {
        self->annoyances.Increment();
        s32 chance = self->stress.value * lbl_80347684 / 2000 +
                     (lbl_80347680 - self->affection.value) * 100 / 4000;
        if (Roll(lbl_80347688, lbl_8034768C) <= chance) {
            if (self->stress.Get() >= lbl_80347690) {
                self->affection.Subtract(lbl_80347694);
            } else if (self->affection.Get() >= lbl_80347698) {
                self->StressStat().Add(lbl_8034769C);
            } else {
                self->StressStat().Add(lbl_803476A0);
            }
        }
        action->Set(2, 2, 0xD2, 3);
    }
}

void UpdateCowMilkYield(Livestock* self) {
    s32 health;
    s32 extra = self->treats.Empty() ? 0 : 80;
    f32 factor = !self->fed ? 0.5f : 1.0f;
    health = self->health.value * lbl_803476C4;
    self->milk.Set(factor * (((14000.0f + health) / 20000.0f) *
                                (extra + (GetCowLactationYield(self) + GetSeasonalMilkYieldRate(self)))));
}

s32 GetCowLactationYield(Livestock* self) {
    if (IsGameTimeUnset(&self->calving)) {
        return 0;
    }
    GameTime elapsed;
    elapsed = *gClock - self->calving;
    elapsed.ticks += self->calving.days * 864000;
    s32 column;
    if (elapsed.TotalDays() <= 11) {
        column = 0;
    } else if (elapsed.TotalDays() <= 16) {
        column = 1;
    } else if (elapsed.TotalDays() <= 21) {
        column = 2;
    } else if (elapsed.TotalDays() <= 26) {
        column = 3;
    } else if (elapsed.TotalDays() <= 31) {
        column = 4;
    } else if (elapsed.TotalDays() <= 36) {
        column = 5;
    } else {
        column = 6;
    }

    s32 row;
    switch (self->kind) {
    default:
    case 0:
        row = 0;
        break;
    case 7:
        row = 1;
        break;
    case 13:
        row = 2;
        break;
    case 19:
        row = 3;
        break;
    }
    return lbl_80250F2C[row][column];
}
}
