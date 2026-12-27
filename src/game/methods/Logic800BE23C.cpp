#include "game/BirdActions.h"
#include "game/ActorSpeed.h"
#include "game/BirdRecord.h"
#include "game/Directions.h"
#include "game/FrameEvents.h"
#include "game/Weather.h"
#include "game/Item.h"
#include "game/Location.h"
#include "game/Field.h"
#include "game/Task.h"
#include "game/MapWorld.h"
#include "game/Random.h"

using BirdActions::Action;

namespace {
struct Stat {
    s32 value;
    s32 maximum;
    s32 minimum;

    Stat(s32 initial, s32 limit) {
        minimum = 0;
        maximum = limit;
        Set(initial);
    }

    void Set(s32 amount) {
        value = amount;
        if (value < minimum) {
            value = minimum;
        } else if (maximum < value) {
            value = maximum;
        }
    }

    void Raise(u32 amount) {
        if (amount <= u32(maximum - value)) {
            value += amount;
        } else {
            value = maximum;
        }
    }

    void Lower(u32 amount) {
        if (amount <= u32(value - minimum)) {
            value -= amount;
        } else {
            value = minimum;
        }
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

} // namespace

struct Bird : AnimalRecord {
    AnimalMovement movement;
    s32 parentId;
    s32 grade;
    Stat affection;
    Stat stress;
    Stat health;
    GameTime eggDeadline;
    GameTime incubationTimer;
    Stat count;
    Stat interactionPenalties;
    Stat interactionTolerance;
    u8 fieldCC[0xC];
    Stat stressTimer;
    Stat feed;
    AnimalDate fieldF0;
    Stat illness;
    u8 resting;
    u8 handFed;
    u8 treated;
    u8 field107;
    GameTime longDeadline;
    GameTime shortDeadline;
    GameTime lastInteraction;
    GameTime nextAction;
    u32 eggId;

    Bird(s32 variant, s32 sex, s32 id, s32 parent, s32 grade);
    virtual bool Sick() const;
    virtual u8 State() const;
    virtual s32 Affection() const;
};

#ifdef AWL_HOST
#include "game/SaveGame.h"
#endif

extern "C" {
#ifndef AWL_HOST
extern u8* gSaveGame;
#endif
void UnsetGameTime(GameTime*);
u8 IsGameTimeUnset(const GameTime*);
void ScheduleBirdRestDeadlines(Bird*);
void RecoverBirdHealthByStressLevel(Bird*);
u8 RollBirdIllness(const Bird*);
u8 CanHenLayEgg(const Bird*);
void ScheduleHenEgg(Bird*);
s32 GetAnimalItemReaction(const ItemInfo**, s32);
void GetBirdAction(Bird*, Action*, s32);
s32 GetBirdInteractionDelayLimit(const Bird*);
u32 GetDuckPairHatchCounter(void*);
void ScheduleBirdAction(Bird*);

extern s32 lbl_80347380;
extern s32 lbl_80347384;
extern s32 lbl_803473B0;
extern s32 lbl_803473B4;
extern s32 lbl_803473B8;
extern s32 lbl_803473BC;
extern s32 lbl_803473C0;
extern s32 lbl_803473C4;
extern s32 lbl_803473E0;
extern s32 lbl_803473E4;
extern s32 lbl_803473E8;
extern s32 lbl_803473EC;
extern s32 lbl_803473F8;
extern s32 lbl_803473FC;
extern s32 lbl_80347400;
extern s32 lbl_80347410;
extern s32 lbl_80347414;
extern s32 lbl_80347418;
extern s32 lbl_8034741C;
extern s32 lbl_80347420;
extern s32 lbl_80347424;
extern s32 lbl_80347428;
extern s32 lbl_8034742C;
extern s32 lbl_80347430;
extern s32 lbl_80347434;
extern s32 lbl_80347438;
extern s32 lbl_8034743C;
extern s32 lbl_80347440;
extern s32 lbl_80347444;
extern s32 lbl_80347448;
extern s32 lbl_8034744C;
extern s32 lbl_80347450;
extern s32 lbl_80347454;
extern s32 lbl_80347458;
extern s32 lbl_8034745C;

static inline s32 Roll(const s32& minimum, const s32& maximum) {
    s32 low = minimum;
    return low + NextRandom() % (maximum - low + 1);
}

void UpdateBirdMinuteStats(Bird* self, u32 events, u8 ready, s32 room) {
    u32 damage = self->variant == 2 ? 2 : 1;
    u32 increase;
    if (self->variant == 3) {
        increase = 25;
    } else {
        increase = 30;
    }
    if (!ready || !self->sex) {
        if (room == 9) {
#ifdef AWL_HOST
            if (gSaveGame->coopFeed.feed.value != gSaveGame->coopFeed.feed.minimum) {
#else
            if (!Field<AnimalStat>(gSaveGame, 0x124A8).Empty()) {
#endif
                self->feed.Increment();
            } else {
                self->feed.Decrement();
            }
        } else {
            self->feed.Increment();
        }
    }
    if (self->stress.value >= lbl_80347380 && !ready) {
        self->health.Lower(damage);
    }
    if (self->feed.Empty() && !ready) {
        self->health.Lower(damage);
    }
    self->stressTimer.Increment();
    if (self->stressTimer.Full()) {
        if (events & 0xC0) {
            self->stress.Raise(increase);
        } else {
            self->stress.Subtract(lbl_80347384);
        }
        self->stressTimer.value = self->stressTimer.minimum;
    }
}

void UpdateBirdAtMidnight(Bird* self) {
    ScheduleBirdRestDeadlines(self);
    if (self->illness.Empty()) {
        RecoverBirdHealthByStressLevel(self);
    } else {
        self->illness.Increment();
    }
    self->handFed = 0;
}

void FinishBirdRest(Bird* self) {
    UnsetGameTime(&self->longDeadline);
    if (!self->field107) {
        self->affection.Subtract(lbl_803473B0);
    }
    self->field107 = 0;
    (void)(self->eggDeadline <= *gClock);
    UnsetGameTime(&self->eggDeadline);
    UnsetGameTime(&self->lastInteraction);
    if (self->health.value <= lbl_803473B4 && self->illness.Empty() && RollBirdIllness(self)) {
        self->illness.Set(lbl_803473B8);
    }
    if (self->treated) {
        if (Roll(lbl_803473BC, lbl_803473C0) <= 80) {
            self->illness.value = self->illness.minimum;
            self->stress.value = self->stress.minimum;
            self->health.Set(lbl_803473C4);
        }
        self->treated = 0;
    } else if (self->illness.Full()) {
#ifdef AWL_HOST
        gSaveGame->eventFlags.story[self->id - 45].Set();
#else
        Field<PriorityMask>(gSaveGame, 0x1207C)[self->id - 45].Set();
#endif
#ifdef AWL_HOST
        gSaveGame->eventFlags.story[self->id - 29].Assign(false);
#else
        Field<PriorityMask>(gSaveGame, 0x1207C)[self->id - 29].value = 0;
#endif
    }
    if (self->variant == 1 && self->illness.Empty()) {
        if (self->count.Full() || !IsGameTimeUnset(&self->incubationTimer)) {
            self->count.value = self->count.minimum;
        } else if (CanHenLayEgg(self)) {
            ScheduleHenEgg(self);
        } else {
            self->count.value = self->count.minimum;
        }
    }
    self->resting = 0;
    self->interactionTolerance.value = self->interactionTolerance.minimum;
    self->interactionPenalties.value = self->interactionPenalties.minimum;
}

u8 RollBirdGradeReaction(const Bird* self) {
    if (self->variant == 2) {
        return 0;
    }
    s32 score;
    s32 minimum;
    s32 base;
    switch (self->grade) {
    case 0:
    default:
        base = 1000;
        break;
    case 1:
        base = 3000;
        break;
    case 2:
        base = 5000;
        break;
    }
    score = self->affection.value - self->stress.value;
    minimum = lbl_803473E0;
    s32 roll = minimum + NextRandom() % (lbl_803473E4 - minimum + 1);
    return roll <= (base + score) / 1000;
}

u8 TryTreatBird(Bird* self) {
    if (self->treated) {
        self->health.Subtract(lbl_803473E8);
        return 0;
    }
    if (self->illness.Empty()) {
        self->health.Subtract(lbl_803473EC);
        return 0;
    }
    self->treated = 1;
    return 1;
}

void ApplyBirdItemReaction(Bird* self, Action* action, s32 itemId) {
    const ItemInfo* item = itemTable;
    item = &itemTable[itemId];
    switch (GetAnimalItemReaction(&item, 6)) {
    case 4:
    case 0:
    default:
        GetBirdAction(self, action, 7);
        break;
    case 1:
        self->affection.Subtract(lbl_803473F8);
        GetBirdAction(self, action, 5);
        break;
    case 2:
        GetBirdAction(self, action, 4);
        break;
    case 3:
        if (self->variant == 2) {
            self->affection.Subtract(lbl_803473FC);
        } else {
            self->stress.Add(lbl_80347400);
        }
        GetBirdAction(self, action, 6);
        break;
    }
}

void ApplyBirdRepeatInteraction(Bird* self, Action* action) {
    u32 penalty;
    u32 repeat;
    u32 initial;
    if (self->variant == 2) {
        initial = 200;
        penalty = 100;
        repeat = 150;
    } else {
        initial = 100;
        penalty = 50;
        repeat = 100;
    }
    if (IsGameTimeUnset(&self->lastInteraction)) {
        self->affection.Raise(initial);
        self->interactionTolerance.value = self->interactionTolerance.maximum;
        GetBirdAction(self, action, 8);
    } else if (self->interactionPenalties.Full()) {
        GetBirdAction(self, action, 9);
    } else {
        GameTime elapsed;
        elapsed = *gClock - self->lastInteraction;
        s32 limit = GetBirdInteractionDelayLimit(self);
        u32 roll = NextRandom() % (limit + 1);
        if (elapsed.TotalMinutes() <= roll) {
            if (self->interactionTolerance.Empty()) {
                self->affection.Lower(penalty);
                self->interactionPenalties.Increment();
                GetBirdAction(self, action, 12);
            } else {
                self->interactionTolerance.Decrement();
                GetBirdAction(self, action, 11);
            }
        } else {
            self->affection.Raise(repeat);
            self->interactionTolerance.value = self->interactionTolerance.maximum;
            GetBirdAction(self, action, 8);
        }
    }
    self->lastInteraction = *gClock;
}

static inline u8 BadWeather() {
    s32 state = gWeather->State();
    if (state == 3 || state == 5 || state == 4) {
        return 1;
    }
    return 0;
}

void ChooseBirdMovementTarget(Bird* self, const Vec* position, const Vec* direction, s32 room) {
    if (!self->movement.arrived) {
        return;
    }
    if (self->variant == 2 || self->variant == 1 || self->variant == 0) {
        if (room == 9) {
            if (Roll(lbl_80347410, lbl_80347414) <= 20) {
                SetAnimalPresetDestination(&self->movement, 0, room, position, -1);
            } else if (Roll(lbl_80347418, lbl_8034741C) <= 75) {
                ChooseAnimalWanderTarget(&self->movement, room, position, direction);
            } else {
                SetAnimalPresetDestination(&self->movement, 1, room, position, -1);
            }
        } else {
            ChooseAnimalWanderTarget(&self->movement, room, position, direction);
        }
        return;
    }

    MapWorld* map = gMapWorld;
    if (room == 9) {
        if (Roll(lbl_80347420, lbl_80347424) <= 20) {
            SetAnimalPresetDestination(&self->movement, 1, room, position, -1);
        } else if (Roll(lbl_80347428, lbl_8034742C) <= 75) {
            ChooseAnimalWanderTarget(&self->movement, room, position, direction);
        } else {
            SetAnimalPresetDestination(&self->movement, 0, room, position, -1);
        }
    } else if (InMap2(map, room, position)) {
        if (Roll(lbl_80347430, lbl_80347434) <= 20) {
            SetAnimalPresetDestination(&self->movement, 10, room, position, self->id);
        } else {
            ChooseAnimalWanderTarget(&self->movement, room, position, direction);
        }
    } else if (map->InObjectArea(room, position)) {
        if (self->variant == 3) {
            if (BadWeather() || Roll(lbl_80347438, lbl_8034743C) <= 35) {
                SetAnimalPresetDestination(&self->movement, 9, room, position, self->id);
            } else {
                ChooseAnimalWanderTarget(&self->movement, room, position, direction);
            }
        } else if (Roll(lbl_80347440, lbl_80347444) <= 50) {
            SetAnimalPresetDestination(&self->movement, 9, room, position, self->id);
        } else {
            ChooseAnimalWanderTarget(&self->movement, room, position, direction);
        }
    } else {
        ChooseAnimalWanderTarget(&self->movement, room, position, direction);
    }
}

void RollHatchlingTraits(s32* variant, s32* type, s32* grade) {
#ifdef AWL_HOST
    if (GetDuckPairHatchCounter(&gSaveGame->animals) >= 5 && Roll(lbl_80347448, lbl_8034744C) >= 30) {
#else
    if (GetDuckPairHatchCounter(gSaveGame + 0x27E60) >= 5 && Roll(lbl_80347448, lbl_8034744C) >= 30) {
#endif
        *variant = 4;
    } else {
        *variant = 2;
    }
    u32 roll = Roll(lbl_80347450, lbl_80347454);
    if (Roll(lbl_80347458, lbl_8034745C) >= 50) {
        *type = 0;
        if (roll >= 60) {
            *grade = 0;
        } else if (roll >= 20) {
            *grade = 1;
        } else {
            *grade = 2;
        }
    } else {
        *type = 1;
        if (roll >= 80) {
            *grade = 0;
        } else if (roll >= 40) {
            *grade = 1;
        } else {
            *grade = 2;
        }
    }
}
}

Bird::Bird(s32 breed, s32 sex, s32 index, s32 parent, s32 quality)
    : AnimalRecord(29, breed, sex, index), parentId(parent), grade(quality),
      affection(0, 10000), stress(0, 10000), health(10000, 10000), count(0, 10),
      interactionPenalties(0, 3), interactionTolerance(0, 2), stressTimer(0, 10),
      feed(800, 800), illness(0, 6), resting(0), handFed(0), treated(0),
      field107(0), eggId(0) {
    if (breed == 0) {
        this->sex = 0;
    } else if (breed == 1) {
        this->sex = 1;
    }
    ConfigureAnimalWandering(&movement, 75, 15, 5, 5, 1.5f, 4.0f);
    movement.speed = ActorSpeed(breed, ActorSpeed::SmallGroup).Get() / 30.0f;
    UnsetGameTime(&eggDeadline);
    UnsetGameTime(&incubationTimer);
    UnsetGameTime(&fieldF0);
    UnsetGameTime(&longDeadline);
    UnsetGameTime(&shortDeadline);
    UnsetGameTime(&lastInteraction);
    UnsetGameTime(&nextAction);
    CopyCurrentGameTime(&birthday);
    ScheduleBirdAction(this);
}

bool Bird::Sick() const {
    return !illness.Empty();
}

u8 Bird::State() const {
    return 0;
}

s32 Bird::Affection() const {
    return affection.value;
}
