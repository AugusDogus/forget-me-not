#include "game/ActorSpeed.h"
#include "game/Barn.h"
#include "game/Directions.h"
#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/Weather.h"
#include "game/Horse.h"
#include "game/Location.h"
#include "game/MapWorld.h"
#include "game/RoomGroup.h"
#include "game/Task.h"

#ifdef AWL_HOST
#include "game/SaveGame.h"
#else
namespace {
struct Save {
    u8 field00[0x123D0];
    Barn barn;
};
} // namespace
#endif

// The weather adjustments and action weights form one data pool.
static s8 weatherAdjustments[8][3] = {
    {-4, 3, 4}, {-3, 2, 3}, {-2, 1, 2}, {-3, 1, 2}, {-4, 2, 3}, {-5, 3, 4}, {-4, 3, 5}, {-4, 4, 6},
};

#ifdef AWL_HOST
__attribute__((used))
#endif
static u8 staminaWeights[2][Horse::CommandCount] = {
    {40, 60, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {30, 70, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
};

static u8 sickWeights[2][Horse::CommandCount] = {
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 80, 20, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 30, 70, 0},
};

static u8 restingWeights[1][Horse::CommandCount] = {
    {0, 0, 25, 25, 25, 25, 0, 0, 0, 0, 0, 0, 0},
};

static u8 exhaustedWeights[2][Horse::CommandCount] = {
    {0, 0, 10, 25, 15, 50, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 15, 30, 15, 40, 0, 0, 0, 0, 0, 0, 0},
};

static u8 barnWeights[2][Horse::CommandCount] = {
    {0, 0, 25, 20, 30, 15, 0, 10, 0, 0, 0, 0, 0},
    {0, 5, 20, 20, 30, 15, 0, 10, 0, 0, 0, 0, 0},
};

static u8 otherWeights[2][Horse::CommandCount] = {
    {0, 0, 20, 15, 35, 20, 0, 10, 0, 0, 0, 0, 0},
    {0, 5, 15, 10, 50, 15, 0, 5, 0, 0, 0, 0, 0},
};

static u8 farmWeights[2][Horse::CommandCount] = {
    {0, 0, 25, 10, 35, 20, 0, 10, 0, 0, 0, 0, 0},
    {0, 5, 20, 10, 40, 15, 0, 10, 0, 0, 0, 0, 0},
};

u8 horseRoutineWeights[3][Horse::CommandCount] = {
    {0, 0, 25, 10, 5, 10, 20, 0, 0, 30, 0, 0, 0},
    {0, 0, 10, 5, 15, 45, 15, 0, 0, 10, 0, 0, 0},
    {0, 20, 10, 10, 15, 15, 15, 5, 10, 0, 0, 0, 0},
};

u8 horseStressWeights[5][Horse::CommandCount] = {
    {0, 0, 15, 10, 10, 10, 35, 0, 0, 20, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 10, 0, 10, 10, 70, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 10, 10, 40, 40, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 25, 25, 25, 25, 0, 0, 0, 0, 0, 0},
};

extern "C" {
#ifdef AWL_HOST
Barn* GetEventBarn(void*);
#else
extern Save* gSaveGame;
#endif
void ReduceHorseCleanlinessInBarn(Horse*);
extern s32 lbl_80346F8C;
extern s32 lbl_80346F90;
extern s32 lbl_80346F94;
void UnsetGameTime(GameTime*);
extern s32 lbl_80346A50;
extern s32 lbl_803470A4;
void ScheduleHorseAction(Horse*);
extern s32 lbl_80346F70;
extern s32 lbl_80346F74;
extern s32 lbl_80346F78;
extern s32 lbl_80346F7C;
extern s32 lbl_80346F80;
extern s32 lbl_80346F84;
extern s32 lbl_80346F88;
void ApplyHorseWeatherStress(Horse*);

static inline u8 DeadlinePassed(Horse* self) {
    return self->DeadlinePassed(*gClock);
}

static inline s32 Choose(Horse* self, u8 alternate, const u8 table[][Horse::CommandCount]) {
    if (!DeadlinePassed(self)) {
        return Horse::NoCommand;
    }
    s32 motion;
    if (alternate) {
        motion = ChooseWeighted(table[0], Horse::CommandCount);
    } else {
        motion = ChooseWeighted(table[1], Horse::CommandCount);
    }
    self->SetDeadline(*gClock);
    return motion;
}

static inline s32 Rest(Horse* self, const u8* weights) {
    if (!DeadlinePassed(self)) {
        return Horse::NoCommand;
    }
    self->SetDeadline(*gClock);
    return ChooseWeighted(weights, Horse::CommandCount);
}

static inline s32 ChooseMotion(Horse* self, u8 alternate, const u8 table[][Horse::CommandCount],
                               const s32& divisor, const s32& low, const s32& high,
                               const s32& altDivisor, const s32& altLow, const s32& altHigh) {
    if (!DeadlinePassed(self)) {
        return Horse::NoCommand;
    }
    s32 motion;
    if (alternate) {
        if (self->stamina.value / divisor >= DrawHorseRange(low, high)) {
            motion = 6;
        } else {
            motion = ChooseWeighted(table[0], Horse::CommandCount);
        }
    } else {
        if (self->stamina.value / altDivisor >= DrawHorseRange(altLow, altHigh)) {
            motion = 6;
        } else {
            motion = ChooseWeighted(table[1], Horse::CommandCount);
        }
    }
    self->SetDeadline(*gClock);
    return motion;
}
}

bool Horse::Sick() const {
    return illness.Get() >= lbl_80346A50;
}

u8 Horse::State() const {
    return cleanliness.Get() <= lbl_803470A4;
}

s32 Horse::Affection() const {
    return affection.Get();
}

Horse::Horse(s32 index)
    : AnimalRecord(27, 6, 0, index), affection(1000, 2000), training(0, 20000, 10000),
      energy(10000, 10000), health(10000, 20000), stress(0, 1000), cleanliness(100, 100),
      stamina(1000, 1000), feedCount(0, 3), repeatAllowance(0, 3), becomingIll(0), treated(0),
      illnessCountdown(0, 99), annoyance(0, 3), stressCounter(0, 10), restDuration(0, 99),
      illness(0, 99) {
    ConfigureAnimalWandering(&movement, 75, 15, 5, 5, 1.5f, 5.0f);
    movement.speed = ActorSpeed(27, ActorSpeed::Group).Get() / 30.0f;
    UnsetGameTime(&deadline);
    UnsetGameTime(&timer);
    UnsetGameTime(&shortDeadline);
    UnsetGameTime(&lastInteraction);
    UnsetGameTime(&lastAction);
    CopyCurrentGameTime(&birthday);
    ScheduleHorseAction(this);
}

extern "C" {
void UpdateHorseMinuteStats(Horse* self, u32 events, s32 room, const Vec* position, f32 speed,
                            u8 riding, u8 moving) {
    RoomInfo info(room);
    if (!InMap2(gMapWorld, room, position) && room != 7) {
        if (!riding) {
            self->stamina.Increment();
        }
    } else if (self->GetStamina().Get() >= lbl_80346F70) {
        self->GetStamina().Decrement();
    }
    if (!moving || (moving && !info.IsInterior() && (events & 1))) {
        self->stressCounter.Increment();
    }
    if (self->stressCounter.value == self->stressCounter.maximum) {
        if (info.IsInterior()) {
            self->stress.Increment();
        } else {
            ApplyHorseWeatherStress(self);
        }
        self->stressCounter.value = self->stressCounter.minimum;
    }
    if (self->GetIllnessCountdown().Get() >= lbl_80346F74 && !riding) {
        self->GetIllnessCountdown().Decrement();
    }
    if (self->GetStamina().Get() >= lbl_80346F78 && speed > 1.5f) {
        self->GetStamina().Subtract(lbl_80346F7C);
    }
    if (self->cleanliness.Empty()) {
        self->health.Decrement();
    }
    if (self->stress.Get() >= lbl_80346F80) {
        self->health.Decrement();
    }
    if (self->stamina.Empty()) {
        self->health.Decrement();
    }
    if (self->GetRestDuration().Get() >= lbl_80346F84) {
        self->GetRestDuration().Decrement();
    }
    if (!riding || speed <= 0.0f) {
        self->energy.Add(lbl_80346F88);
    }
}

void ApplyHorseWeatherStress(Horse* self) {
    GameTime* clock = gClock;
    u32 period = clock->Season() * 2;
    if (clock->Day() >= 5) {
        ++period;
    }
    int weather;
    switch (gWeather->State()) {
    case 3:
    case 4:
        weather = 1;
        break;
    case 5:
        weather = 2;
        break;
    default:
        weather = 0;
        break;
    }
    self->stress.Add(weatherAdjustments[period][weather]);
}

static inline void UpdateFeed(Horse* self, s32 room) {
    RoomInfo info(room);
#ifndef AWL_HOST
    Barn* barn = &gSaveGame->barn;
#endif
    if (self->feedCount.Empty() && self->stamina.Empty()) {
        self->health.Subtract(lbl_80346F8C);
    }
#ifdef AWL_HOST
    if (info.IsInterior() && self->cleanliness.Get() > u32(gSaveGame->barn.feed.value)) {
#else
    if (info.IsInterior() && self->cleanliness.Get() > Field<u32>(barn, 4)) {
#endif
        ReduceHorseCleanlinessInBarn(self);
    } else {
        self->cleanliness.Subtract(lbl_80346F90);
    }
    self->feedCount.value = self->feedCount.minimum;
}

void UpdateHorseFeedAtNoon(Horse* self, s32 room) {
    UpdateFeed(self, room);
}

void UpdateHorseAtMidnight(Horse* self, s32 room) {
    RoomInfo info(room);
    ScheduleHorseDailyTimers(self);
    UpdateFeed(self, room);
    if (self->GetIllness().Get() >= lbl_80346F94) {
        self->GetIllness().Increment();
    }
    GameTime* clock = gClock;
    if (clock->Chapter() == 5 && (clock->Season() == 2 || clock->Season() == 3)) {
#ifdef AWL_HOST
        gSaveGame->eventFlags.story[self->id - 45].Set();
#else
        Field<PriorityMask>(gSaveGame, 0x1207C)[self->id - 45].Set();
#endif
    }
}

extern void* gFieldManager;
u8 FindNearestGrassPatch(void*, Vec*, const Vec*, s32);
extern s32 lbl_803470B4;
extern s32 lbl_803470B8;
extern s32 lbl_803470BC;
extern s32 lbl_803470C0;
extern s32 lbl_803470C4;
extern s32 lbl_803470C8;
extern s32 lbl_803470CC;
extern s32 lbl_803470D0;
extern s32 lbl_803470D4;
extern s32 lbl_803470D8;
extern s32 lbl_803470DC;
extern s32 lbl_803470E0;
extern s32 lbl_803470E4;
extern s32 lbl_803470E8;
extern s32 lbl_803470EC;
extern s32 lbl_803470F0;
extern s32 lbl_803470F4;
extern s32 lbl_803470F8;
extern s32 lbl_80347104;
extern s32 lbl_80347108;
extern s32 lbl_8034710C;
extern s32 lbl_80347110;
extern s32 lbl_80347114;
extern s32 lbl_80347118;

s32 ChooseHorseCommandWhileMoving(Horse* self, const Vec* position, const Vec*, s32 room, u8 first, u8 second, s32) {
#ifdef AWL_HOST
    Barn& barn = *GetEventBarn(gSaveGame);
#else
    Save* save = gSaveGame;
#endif
    s32 motion = Horse::NoCommand;
    if (!self->illness.Empty()) {
        motion = Choose(self, second, sickWeights);
    } else if (!self->restDuration.Empty()) {
        motion = Rest(self, restingWeights[0]);
    } else if (self->energy.value <= lbl_80347104) {
        motion = Choose(self, first, exhaustedWeights);
    } else if (self->GetStamina().Empty() && room == 7) {
#ifdef AWL_HOST
        if (barn.HasAnyFeed()) {
            u8 stall = barn.Nearest(position);
            Vec target = *barn.Position(stall);
#else
        if (save->barn.HasAnyFeed()) {
            u8 stall = save->barn.Nearest(position);
            Vec target = *save->barn.Position(stall);
#endif
            SetAnimalTargetOnModeChange(&self->movement, 12, &target, room, position, stall);
            return 6;
        }
    } else if (self->GetStamina().Get() <= lbl_80347108) {
        if (room == 7) {
#ifdef AWL_HOST
            s32 stall = barn.Find(self->id);
            if (barn.HasFeed(stall)) {
                SetAnimalTargetOnModeChange(&self->movement, 13, barn.Position(stall), room, position, stall);
#else
            Barn& barn = save->barn;
            if (barn.HasFeed(barn.Find(self->id))) {
                s32 id = self->id;
                SetAnimalTargetOnModeChange(&self->movement, 13, save->barn.Position(save->barn.Find(id)), room,
                            position, save->barn.Find(id));
#endif
                return 6;
            }
            motion = ChooseMotion(self, first, barnWeights, lbl_803470B4, lbl_803470B8,
                                  lbl_803470BC, lbl_803470C0, lbl_803470C4, lbl_803470C8);
            if (motion == 6 && self->movement.arrived && DrawHorseRange(lbl_8034710C, lbl_80347110) <= 25) {
                SetAnimalPresetDestination(&self->movement, 3, room, position, -1);
                return 6;
            }
        } else if (gMapWorld->InFarm(room, position)) {
            Vec target;
            if (FindNearestGrassPatch(gFieldManager, &target, position, 3)) {
                if (position->x != target.x || position->z != target.z) {
                    SetAnimalTargetOnModeChange(&self->movement, 14, &target, room, position, -1);
                    return 6;
                }
            } else {
                motion = ChooseMotion(self, first, farmWeights, lbl_803470E4, lbl_803470E8,
                                      lbl_803470EC, lbl_803470F0, lbl_803470F4, lbl_803470F8);
                if (motion == 6 && self->movement.arrived &&
                    DrawHorseRange(lbl_80347114, lbl_80347118) <= 5) {
                    SetAnimalPresetDestination(&self->movement, 2, room, position, -1);
                    return 6;
                }
            }
        } else {
            motion = ChooseMotion(self, first, otherWeights, lbl_803470CC, lbl_803470D0,
                                  lbl_803470D4, lbl_803470D8, lbl_803470DC, lbl_803470E0);
        }
    }
    return motion;
}
}
