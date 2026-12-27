#include "game/ActorSpeed.h"
#include "game/BirdRecord.h"
#include "game/Directions.h"
#include "game/FrameEvents.h"
#include "game/Item.h"
#include "game/Random.h"

namespace {
struct Stat {
    s32 value;
    s32 maximum;
    s32 minimum;

    Stat(s32 initial, s32 limit, s32 lower = 0) {
        minimum = lower;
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

inline s32 Draw(const s32& minimum, const s32& maximum) {
    return minimum + NextRandom() % (maximum - minimum + 1);
}
} // namespace

struct Companion : AnimalRecord {
    AnimalMovement movement;
    Stat affection;
    Stat health;
    Stat stress;
    Stat cleanliness;
    Stat feed;
    Stat statA8;
    Stat statB4;
    u8 handFed;
    u8 becomingIll;
    u8 treated;
    u8 milked;
    Stat illnessCountdown;
    Stat statD0;
    Stat statDC;
    GameTime timeE8;
    GameTime restDeadline;
    GameTime deadline;
    GameTime lastInteraction;
    GameTime lastAction;
    Stat illness;
    Stat treatments;
    Stat stat128;
    Stat chaseDrive;
    Stat woolScore;
    Stat woolGrade;
    AnimalDate lastShearing;
    u8 woolReady;
    u8 talked;
    u8 petted;
    s32 form;

    Companion(s32 type, s32 id);
    virtual bool Sick() const;
    virtual u8 State() const;
    virtual s32 Affection() const;
};

extern "C" {
extern s32 lbl_80347140;
extern s32 lbl_80347144;
extern s32 lbl_80347148;
extern const s32 lbl_8034A9D0;
void UnsetGameTime(GameTime*);
void ScheduleSheepGoatMotion(Companion*);
}

Companion::Companion(s32 type, s32 index)
    : AnimalRecord(type, 6, type == 24 ? 0 : (type == 25 ? 0 : 1), index),
      affection(1000, 2000), health(10000, 20000), stress(0, 1000),
      cleanliness(100, 100), feed(800, 800), statA8(0, 3), statB4(0, 2), handFed(0),
      becomingIll(0), treated(0), milked(0), illnessCountdown(0, 99), statD0(0, 3),
      statDC(0, 10), illness(0, 10), treatments(0, 3),
      stat128(Draw(lbl_80347140, lbl_8034A9D0), 99),
      chaseDrive(700 + Draw(lbl_80347144, lbl_80347148), 999), woolScore(30, 99), woolGrade(2, 10),
      woolReady(1), talked(0), petted(0), form(2) {
    ConfigureAnimalWandering(&movement, 25, 30, 30, 15, 1.5f, 5.0f);
    movement.speed = ActorSpeed(type, ActorSpeed::Group).Get() / 30.0f;
    UnsetGameTime(&timeE8);
    UnsetGameTime(&restDeadline);
    UnsetGameTime(&deadline);
    UnsetGameTime(&lastInteraction);
    UnsetGameTime(&lastAction);
    UnsetGameTime(&lastShearing);
    CopyCurrentGameTime(&birthday);
    ScheduleSheepGoatMotion(this);
}

bool Companion::Sick() const {
    return !illness.Empty();
}

extern "C" {
extern s32 lbl_803471D4;
extern s32 lbl_803471D8;
extern s32 lbl_803471DC;
extern s32 lbl_803471E0;
extern s32 lbl_803471E4;
extern s32 lbl_803471E8;
extern s32 lbl_803471EC;
extern s32 lbl_803471F0;
s32 GetAnimalItemReaction(const ItemInfo**, s32);

void ApplyCompanionHandFeeding(Companion* self, s32 itemId) {
    if (itemId == 3) {
        self->affection.Add(lbl_803471D4);
        self->stress.Subtract(lbl_803471D8);
        self->handFed = 1;
        self->feed.Add(lbl_803471DC);
    } else {
        const ItemInfo* item = itemTable;
        item = &itemTable[itemId];
        if (GetAnimalItemReaction(&item, 3) == 0) {
            self->affection.Add(lbl_803471E0);
        }
        if (itemId == 4) {
            if (self->statA8.Full()) {
                self->health.Subtract(Draw(lbl_803471E4, lbl_803471E8));
            }
            self->statA8.Increment();
        }
        self->feed.Add(lbl_803471EC);
        self->stress.Subtract(lbl_803471F0);
    }
}
}
