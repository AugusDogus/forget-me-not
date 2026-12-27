#include "game/Wind.h"
#include "game/DayTimer.h"
#include "game/FrameEvents.h"
#include "game/Random.h"

namespace Wind {
struct Effect {
#ifdef AWL_HOST
    // WindSway stores the mode and frame after its native vtable pointer.
    virtual ~Effect();
    s32 mode;
    s32 frame;
#else
    u8 prefix[0xC];
#endif
    s32 duration;
    Vec axis;
    Vec direction;
    f32 strength;
    Vec first;
    Vec last;
    f32 blend;
};

struct Chances {
    s32 increase;
    s32 decrease;
};
} // namespace Wind

using namespace Wind;
extern "C" {
extern Effect plantWindSway;
extern Effect grassWindSway;
extern void* gMapMotion;

// Rows select the current speed level. Columns begin at the four hours below.
extern const f32 windHours[4] = {5.0f, 9.0f, 16.0f, 20.0f};
extern const Chances windChances[4][4][4] = {
    { // Spring
        {{20, 0}, {30, 0}, {15, 0}, {30, 0}},
        {{10, 40}, {30, 30}, {10, 30}, {30, 30}},
        {{5, 60}, {20, 50}, {5, 60}, {25, 35}},
        {{0, 60}, {0, 50}, {0, 50}, {0, 50}},
    },
    { // Summer
        {{10, 0}, {20, 0}, {10, 0}, {25, 0}},
        {{5, 60}, {20, 40}, {10, 40}, {25, 30}},
        {{0, 70}, {10, 50}, {5, 50}, {10, 35}},
        {{0, 60}, {0, 40}, {0, 40}, {0, 50}},
    },
    { // Fall
        {{25, 0}, {40, 0}, {30, 0}, {30, 0}},
        {{15, 30}, {40, 20}, {30, 25}, {30, 30}},
        {{0, 40}, {5, 50}, {0, 60}, {5, 60}},
        {{0, 80}, {0, 70}, {0, 80}, {0, 70}},
    },
    { // Winter
        {{30, 0}, {40, 0}, {35, 0}, {40, 0}},
        {{15, 30}, {30, 20}, {35, 20}, {35, 15}},
        {{10, 30}, {20, 25}, {5, 30}, {25, 20}},
        {{0, 70}, {0, 50}, {0, 50}, {0, 50}},
    },
};

// Seasonal weights for the eight compass directions.
s32 windDirectionWeights[4][8] = {
    {50, 25, 10, 0, 0, 0, 5, 10},
    {10, 20, 40, 20, 10, 0, 0, 0},
    {0, 0, 5, 10, 40, 30, 15, 0},
    {10, 0, 0, 0, 10, 10, 60, 10},
};

extern s32 windSpeedRollMin;
extern s32 windSpeedRollMax;
extern s32 windDirectionRollMin;
extern s32 windDirectionRollMax;
extern s32 windTurnRollMin;
extern s32 windTurnRollMax;
void SetWindSwayAngle(Effect*, f32);
void AdvanceWindSwayFrame(Effect*);
void* SetMapMotionSpeed(void*, s32, f32);
f32 InterpolateRangeValue(f32, f32, f32, f32, f32);
double cos(double);
double sin(double);
}

static inline void CopyVector(Vec& dest, const Vec& src) {
    dest.x = src.x;
    dest.y = src.y;
    dest.z = src.z;
}

extern "C" void UpdateWindEffects(Wind::Manager* wind) {
    UpdateWindSpeed(&wind->speed);
    UpdateWindDirection(&wind->direction);
    f32 speed = GetInterpolatedWindSpeed(&wind->speed) / 3.0f;
    Vec direction;
    GetWindDirectionVector(&wind->direction, &direction);
    CopyVector(plantWindSway.axis, direction);
    SetWindSwayAngle(&plantWindSway, 1.0471976f);
    plantWindSway.duration = 120;
    plantWindSway.strength = 0.06f * speed;
    AdvanceWindSwayFrame(&plantWindSway);
    Vec up = {0.0f, 1.0f, 0.0f};
    CopyVector(grassWindSway.axis, up);
    CopyVector(grassWindSway.direction, direction);
    grassWindSway.duration = 60;
    grassWindSway.strength = 0.3f * speed;
    Vec first, last;
    f32 blend;
    GetWindDirectionBlend(&wind->direction, &first, &last, &blend);
    CopyVector(grassWindSway.first, first);
    CopyVector(grassWindSway.last, last);
    grassWindSway.blend = blend;
    AdvanceWindSwayFrame(&grassWindSway);
    SetMapMotionSpeed(gMapMotion, 23, speed);
}

// Take the shortest signed distance around midnight or around the compass.
static inline s32 Difference(s32 value, s32 start, s32 period) {
    if (value >= start + period / 2)
        value -= period;
    else if (start > value + period / 2)
        start -= period;
    return value - start;
}

static inline s32 Roll(s32 low, const s32& high) {
    return low + NextRandom() % (high - low + 1);
}

static inline s32 TimeOfDay(s32 now) {
    int time = 0;
    for (; time < 4; ++time) {
        if (now < 3600.0f * windHours[time])
            break;
    }
    time = (time + 3) % 4;
    return time;
}

static inline u32 SpeedInterval() {
    return gDayTimer->Seconds() / 1800;
}

extern "C" void UpdateWindSpeed(Speed* speed) {
    GameClock* clock = GameClock::Instance();
    s32 now = gDayTimer->Seconds();
    if (speed->current != speed->target) {
        if (Difference(now, speed->end, 86400) >= 0)
            speed->current = speed->target;
        else if (Difference(now, speed->begin, 86400) < 0)
            speed->target = speed->current;
    }
    u32 interval = SpeedInterval();
    if (interval != speed->interval && speed->current == speed->target) {
        s32 level = speed->target;
        s32 time = TimeOfDay(now);
        const Chances& chances = windChances[clock->Season()][level][time];
        s32 low = windSpeedRollMin;
        s32 roll = low + NextRandom() % (windSpeedRollMax - low + 1);
        s32 step;
        if (roll < chances.increase)
            step = 1;
        else if (roll < chances.increase + chances.decrease)
            step = -1;
        else
            step = 0;
        if (step != 0) {
            speed->current = speed->target;
            speed->target = speed->current + step;
            if (speed->target < 0)
                speed->target = 0;
            if ((u32)speed->target >= 4)
                speed->target = 3;
            speed->begin = interval * 1800;
            speed->end = speed->begin + 1800;
        }
    }
    speed->interval = interval;
}

extern "C" f32 GetInterpolatedWindSpeed(const Speed* speed) {
    s32 now = gDayTimer->Seconds();
    if (speed->current != speed->target) {
        return InterpolateRangeValue(speed->current, speed->target, speed->begin, speed->end, now);
    }
    return speed->target;
}

extern "C" void UpdateWindDirection(Direction* direction) {
    GameClock* clock = gClock;
    s32 now = gDayTimer->Seconds();
    if (direction->current != direction->target) {
        if (Difference(now, direction->end, 86400) >= 0)
            direction->current = direction->target;
        else if (Difference(now, direction->begin, 86400) < 0)
            direction->target = direction->current;
    }
    u32 interval = gDayTimer->Seconds() / 10800;
    if (interval != direction->interval && direction->current == direction->target) {
        s32 sum = 0;
        s32 roll = Roll(windDirectionRollMin, windDirectionRollMax);
        s32 index;
        for (index = 0; (u32)index < 8; ++index) {
            sum += windDirectionWeights[clock->Season()][index];
            if (roll < sum)
                break;
        }
        if ((u32)index >= 8)
            index = 0;
        if (index != direction->target) {
            s32 delta = Difference(index, direction->target, 8);
            u32 distance;
            s32 turn;
            if (delta >= 0) {
                distance = delta;
                turn = 1;
            } else {
                distance = -delta;
                turn = -1;
            }
            if (distance == 4)
                turn = Roll(windTurnRollMin, windTurnRollMax) == 0 ? 1 : -1;
            direction->current = direction->target;
            direction->target = (direction->current + distance * turn + 8) % 8;
            direction->begin = interval * 10800;
            direction->end = direction->begin + distance * 900;
            direction->turn = turn;
        }
    }
    direction->interval = interval;
}

static inline f32 Angle(f32 value) {
    const f32 circle = 6.2831855f;
    f32 angle = circle * value / 8.0f;
    return circle - angle;
}

static inline f32 CurrentAngle(const Direction* direction) {
    s32 now = gDayTimer->Seconds();
    f32 value;
    if (direction->current != direction->target) {
        s32 delta = Difference(direction->target, direction->current, 8);
        s32 distance = delta >= 0 ? delta : -delta;
        value = InterpolateRangeValue(direction->current, direction->current + distance * direction->turn,
                            direction->begin, direction->end, now);
    } else {
        value = direction->target;
    }
    return Angle(value);
}

static inline void SetDirection(Vec* vector, f32 angle) {
    vector->z = -(f32)cos(angle);
    vector->x = -(f32)sin(angle);
    vector->y = 0.0f;
}

extern "C" f32 GetWindDirectionAngle(const Direction* direction) {
    return CurrentAngle(direction);
}

extern "C" void GetWindDirectionVector(const Direction* direction, Vec* vector) {
    SetDirection(vector, CurrentAngle(direction));
}

extern "C" void GetWindDirectionBlend(const Direction* direction, Vec* first, Vec* last, f32* blend) {
    s32 now = gDayTimer->Seconds();
    if (direction->current != direction->target) {
        SetDirection(first, Angle(direction->current));
        SetDirection(last, Angle(direction->target));
        *blend = (f32)(now - direction->begin) / (direction->end - direction->begin);
    } else {
        SetDirection(first, Angle(direction->current));
        CopyVector(*last, *first);
        *blend = 0.0f;
    }
}
