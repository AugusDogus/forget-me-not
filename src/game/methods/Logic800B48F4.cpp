#include "game/FrameEvents.h"
#include "game/Item.h"
#include "game/Random.h"
#ifdef AWL_HOST
#include "game/AnimalData.h"
#include "game/AnimalMovement.h"
#endif

namespace {
struct Stat {
    s32 value;
    s32 maximum;
    s32 minimum;

    s32 Get() const {
        return value;
    }

    bool Empty() const {
        return value == minimum;
    }

    bool Full() const {
        return value == maximum;
    }

    void Increment() {
        if (value < maximum) {
            ++value;
        }
    }

    void Decrement() {
        if (minimum < value) {
            --value;
        }
    }

    void Add(s32 amount) {
        if (amount < 0) {
            if (minimum - amount <= value) {
                value += amount;
            } else {
                value = minimum;
            }
        } else {
            if (amount <= maximum - value) {
                value += amount;
            } else {
                value = maximum;
            }
        }
    }

    void Subtract(s32 amount) {
        if (amount < 0) {
            if (value <= maximum - amount) {
                value -= amount;
            } else {
                value = maximum;
            }
        } else {
            if (amount <= value - minimum) {
                value -= amount;
            } else {
                value = minimum;
            }
        }
    }
};

#ifdef AWL_HOST
struct Animal : AnimalRecord {
    AnimalMovement movement;
#else
struct Animal {
    u8 field00[0x6C];
#endif
    Stat stat6C;
    Stat stat78;
    Stat stat84;
    Stat stat90;
    Stat stat9C;
    Stat statA8;
    Stat statB4;
    u8 flagC0;
    u8 flagC1;
    u8 flagC2;
    u8 fieldC3[0xD];
    Stat statD0;
#ifdef AWL_HOST
    Stat statDC;
    GameTime timeE8;
    GameTime restDeadline;
    GameTime deadline;
#else
    u8 fieldDC[0x24];
#endif
    GameTime lastInteraction;
    GameTime lastAction;
    Stat stat110;
    Stat stat11C;
    Stat stat128;
    Stat stat134;
    Stat stat140;
    Stat stat14C;

    Stat& Mutable84() {
        return stat84;
    }
};

struct Action {
    s32 motion;
    s32 mode;
    u16 sound;
    s32 effect;

    void Set(s32 newMotion, s32 newMode, u16 newSound, s32 newEffect) {
        motion = newMotion;
        mode = newMode;
        sound = newSound;
        effect = newEffect;
    }
};

inline s32 Draw(const s32& minimum, const s32& maximum) {
    return minimum + NextRandom() % (maximum - minimum + 1);
}
} // namespace

extern "C" {
extern s32 lbl_803471F4;
extern s32 lbl_803471F8;
extern s32 lbl_803471FC;
extern s32 lbl_80347200;
extern s32 lbl_80347204;
extern s32 lbl_80347208;
extern s32 lbl_8034720C;
extern s32 lbl_80347210;
extern s32 lbl_80347214;
extern s32 lbl_80347218;
extern s32 lbl_8034721C;
extern s32 lbl_80347220;
extern s32 lbl_80347224;
extern s32 lbl_80347228;
extern s32 lbl_8034723C;
extern s32 lbl_80347240;
extern s32 lbl_80347244;
extern s32 lbl_80347248;
extern s32 lbl_8034724C;
extern s32 lbl_80347264;
extern s32 lbl_80347268;
extern s32 lbl_8034726C;
extern s32 lbl_80347270;
extern s32 lbl_80347274;
extern s32 lbl_80347278;
extern s32 lbl_8034727C;
extern s32 lbl_80347280;
extern s32 lbl_80347284;
extern s32 lbl_80347288;
extern s32 lbl_8034728C;
extern s32 lbl_80347290;
extern s32 lbl_80347294;
extern s32 lbl_80347298;
extern s32 lbl_8034729C;
extern s32 lbl_803472A0;
extern s32 lbl_803472A4;
extern s32 lbl_803472A8;
extern s32 lbl_803472AC;
extern s32 lbl_803472B0;
extern s32 lbl_803472B4;
extern s32 lbl_803472B8;
extern s32 lbl_803472BC;
extern s32 lbl_803472C0;
extern s32 lbl_803472C4;
extern s32 lbl_803472C8;
extern s32 lbl_803472CC;
extern s32 lbl_803472D0;
extern s32 lbl_803472D4;
extern s32 lbl_803472D8;
extern s32 lbl_803472DC;
extern s32 lbl_803472E0;
extern s32 lbl_803472E4;
extern s32 lbl_803472F0;
extern s32 lbl_803472F4;
extern s32 lbl_803472F8;
extern s32 lbl_803472FC;
extern s32 lbl_80347300;

void ApplyCompanionAutoFeeding(Animal* self, s32 mode) {
    if (mode != 4) {
        self->stat84.Subtract(lbl_803471F4);
        self->stat9C.Add(lbl_803471F8);
        self->flagC0 = 1;
        return;
    }
    if (self->statA8.Full()) {
        self->stat78.Subtract(Draw(lbl_803471FC, lbl_80347200));
    }
    self->statA8.Increment();
    self->stat9C.Add(lbl_80347204);
}

static inline u8 IsReady(Animal* self) {
    GameTime elapsed;
    elapsed = *gClock - self->lastAction;
    s32 limit = 360 - lbl_80347208 * self->stat6C.value / 100;
    if (elapsed.TotalMinutes() >= NextRandom() % (limit + 1)) {
        return 1;
    }
    return 0;
}

void ApplyCompanionBrushing(Animal* self, Action* action) {
    if (IsReady(self)) {
        self->stat84.Subtract(lbl_8034720C);
        action->Set(21, 1, 0xE2, 6);
    } else {
        action->Set(21, 0, 0xE3, 12);
    }
    self->lastAction = *gClock;
}

void ApplyCompanionWashing(Animal* self, Action* action) {
    if (IsReady(self)) {
        self->stat84.Subtract(lbl_80347210);
        action->Set(21, 1, 0xE2, 6);
    } else {
        action->Set(21, 0, 0xE3, 12);
    }
    self->stat90.value = self->stat90.maximum;
    self->lastAction = *gClock;
}

void ApplyCompanionMedicine(Animal* self, Action* action) {
    if (self->stat110.value != self->stat110.minimum) {
        if (self->flagC2) {
            self->stat78.Subtract(lbl_80347214);
            action->Set(29, 11, 0xFFFF, 9);
        } else {
            self->flagC2 = 1;
            action->Set(29, 11, 0xFFFF, 6);
        }
    } else {
        self->stat78.Subtract(lbl_80347218);
        action->Set(29, 11, 0xFFFF, 9);
    }
}

void ApplyCompanionAnnoyancePenalty(Animal* self) {
    if (self->statD0.Full()) {
        return;
    }
    self->statD0.Increment();
    s32 score =
        self->stat84.value * lbl_80347268 / 2000 + (lbl_80347264 - self->stat6C.value) * 100 / 4000;
    s32 roll = Draw(lbl_8034726C, lbl_80347270);
    if (score < roll) {
        return;
    }
    if (self->stat84.Get() >= lbl_80347274) {
        self->stat6C.Subtract(lbl_80347278);
    } else if (self->stat6C.Get() >= lbl_8034727C) {
        self->Mutable84().Add(lbl_80347280);
    } else {
        self->Mutable84().Add(lbl_80347284);
    }
}

void UpdateSheepWoolGrade(Animal* self) {
    s32 value6C = self->stat6C.value;
    if (value6C < lbl_80347288) {
        self->stat140.Subtract(lbl_8034728C);
    } else if (value6C < lbl_80347290) {
        self->stat140.Subtract(lbl_80347294);
    } else if (value6C >= lbl_80347298) {
        if (value6C < lbl_8034729C) {
            self->stat140.Add(lbl_803472A0);
        } else if (value6C < lbl_803472A4) {
            self->stat140.Add(lbl_803472A8);
        } else {
            self->stat140.Add(lbl_803472AC);
        }
    }

    s32 value84 = self->stat84.value;
    if (value84 < lbl_803472B0) {
        self->stat140.Add(lbl_803472B4);
    } else if (value84 >= lbl_803472B8) {
        self->stat140.Subtract(lbl_803472BC);
    }

    s32 value90 = self->stat90.value;
    if (value90 < lbl_803472C0) {
        self->stat140.Subtract(lbl_803472C4);
    } else if (value90 >= lbl_803472C8) {
        self->stat140.Add(lbl_803472CC);
    }

    s32 total = self->stat140.value;
    if (total < lbl_803472D0) {
        self->stat14C.Subtract(lbl_803472D4);
    } else if (total < lbl_803472D8) {
        self->stat14C.Subtract(lbl_803472DC);
    } else if (total >= lbl_803472E0) {
        self->stat14C.Add(lbl_803472E4);
    }
}

u8 ShouldSheepChaseTarget(Animal* self) {
    s32 score = self->stat134.value / lbl_803472F8 - self->stat128.value;
    s32 minimum = lbl_803472FC;
    s32 adjustment = minimum + NextRandom() % (lbl_80347300 - minimum + 1);
    s32 rollMin = lbl_803472F0;
    s32 roll = rollMin + NextRandom() % (lbl_803472F4 - rollMin + 1);
    if (roll <= score + adjustment) {
        return 1;
    }
    return 0;
}

void SetCompanionAffectionReaction(Animal* self, Action* action, s32 mode);
void SetCompanionAnnoyanceReaction(Animal* self, Action* action, s32 mode);
s32 GetAnimalItemReaction(const ItemInfo**, s32);

void ResolveCompanionAffectionInteraction(Animal* self, Action* action, s32 amount, s32 longLimit, s32 shortLimit,
                 u8 repeat) {
    action->Set(29, 11, 0xFFFF, 12);
    if (self->statD0.Full() && Draw(lbl_8034721C, lbl_80347220) >= 5) {
        action->sound = 0xE3;
    } else if (!repeat) {
        self->stat6C.Add(amount);
        self->statB4.value = self->statB4.maximum;
        SetCompanionAffectionReaction(self, action, 6);
        action->effect = 0;
    } else {
        GameTime elapsed;
        elapsed = *gClock - self->lastInteraction;
        if (elapsed.TotalMinutes() <= Draw(lbl_80347224, longLimit)) {
            if (elapsed.TotalMinutes() <= Draw(lbl_80347228, shortLimit)) {
                if (self->statB4.Empty()) {
                    if (elapsed.TotalMinutes() > 10) {
                        SetCompanionAnnoyanceReaction(self, action, 4);
                    }
                } else {
                    self->statB4.Decrement();
                    SetCompanionAffectionReaction(self, action, 0);
                }
            } else {
                SetCompanionAffectionReaction(self, action, 0);
            }
        } else {
            self->stat6C.Add(amount);
            self->statB4.value = self->statB4.maximum;
            SetCompanionAffectionReaction(self, action, 6);
            action->effect = 0;
        }
    }
    self->lastInteraction = *gClock;
}

void ResolveCompanionShownItemReaction(Animal* self, Action* action, s32 itemId) {
    const ItemInfo* item = itemTable;
    item = &itemTable[itemId];
    s32 reaction = GetAnimalItemReaction(&item, 3);
    action->Set(29, 0, 0xFFFF, 12);
    switch (reaction) {
    case 2:
    default:
        action->motion = 24;
        action->effect = 10;
        break;
    case 1:
        SetCompanionAnnoyanceReaction(self, action, 0);
        break;
    case 0:
    case 3:
    case 4:
        break;
    }
}

void SetCompanionAffectionReaction(Animal* self, Action* action, s32 mode) {
    if (mode == 6) {
        if (self->stat110.value != self->stat110.minimum) {
            mode = 4;
        } else if (self->stat6C.value < lbl_8034723C) {
            mode = 0;
        } else if (self->stat6C.value < lbl_80347240) {
            mode = 1;
        } else if (self->stat6C.value < lbl_80347244) {
            mode = 2;
        } else {
            mode = 3;
        }
    }
    action->Set(29, 11, 0xFFFF, 12);
    switch (mode) {
    case 0:
    default:
        action->motion = 9;
        action->mode = 6;
        action->sound = 0xE2;
        break;
    case 1:
        action->motion = 21;
        action->mode = 1;
        action->sound = 0xE2;
        break;
    case 2:
        action->motion = 21;
        action->mode = 1;
        action->sound = 0xE2;
        break;
    case 3:
        action->motion = 18;
        action->mode = 1;
        action->sound = 0xE2;
        break;
    case 4:
        action->motion = 21;
        action->sound = 0xE3;
        break;
    }
}

void SetCompanionAnnoyanceReaction(Animal* self, Action* action, s32 mode) {
    if (mode == 4) {
        if (self->stat110.value != self->stat110.minimum) {
            mode = 2;
        } else {
            mode = 0;
        }
    }
    action->Set(29, 11, 0xFFFF, 12);
    switch (mode) {
    case 0:
    default:
        if (!self->statD0.Full()) {
            self->stat6C.Subtract(lbl_80347248);
            self->statD0.Increment();
            action->mode = 0;
            action->sound = 0xE3;
            action->effect = 3;
        }
        break;
    case 1:
        action->motion = 19;
        action->mode = 2;
        action->sound = 0xE3;
        break;
    case 2:
        if (!self->statD0.Full()) {
            self->stat6C.Subtract(lbl_8034724C);
            self->statD0.Increment();
            action->motion = 21;
            action->mode = 0;
            action->sound = 0xE3;
        }
        break;
    }
}
}
