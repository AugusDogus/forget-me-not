#include "game/FrameEvents.h"
#include "game/Weather.h"
#include "game/Random.h"

Weather::~Weather() {}

extern const WeatherChoice springToSummerState4[];
extern const WeatherChoice summerToFallState4[];
extern const WeatherChoice summerState4[];
extern const WeatherChoice fallState4[];
extern const WeatherChoice winterState5[];

extern "C" {
// Each season has six lists, one per current weather state. The last choice has chance 255.
static const WeatherChoice springToSummer0[] = {
    {8, 80}, {1, 80}, {6, 60}, {7, 50}, {0, 255},
};
static const WeatherChoice springToSummer1[] = {
    {10, 70}, {2, 70}, {8, 70}, {9, 50}, {6, 50}, {1, 50}, {7, 50}, {0, 255},
};
static const WeatherChoice springToSummer2[] = {
    {10, 80}, {3, 70}, {16, 60}, {12, 60}, {8, 50}, {2, 50}, {9, 50}, {1, 50}, {7, 255},
};
static const WeatherChoice springToSummer3[] = {
    {12, 70}, {2, 70}, {3, 60}, {10, 60}, {9, 60}, {17, 60}, {16, 50}, {5, 255},
};
static const WeatherChoice springToSummer5[] = {
    {12, 80}, {3, 60}, {17, 60}, {16, 50}, {5, 255},
};
static const WeatherChoice* springToSummer[6] = {
    springToSummer0, springToSummer1, springToSummer2,
    springToSummer3, springToSummerState4, springToSummer5,
};

static const WeatherChoice summerToFall0[] = {
    {8, 80}, {1, 60}, {6, 60}, {7, 50}, {0, 255},
};
static const WeatherChoice summerToFall1[] = {
    {9, 70}, {10, 70}, {8, 60}, {2, 60}, {6, 50}, {7, 50}, {1, 50}, {0, 255},
};
static const WeatherChoice summerToFall2[] = {
    {12, 70}, {3, 60}, {10, 60}, {8, 50}, {2, 50}, {9, 50}, {1, 50}, {16, 60}, {7, 255},
};
static const WeatherChoice summerToFall3[] = {
    {10, 70}, {17, 70}, {12, 50}, {2, 50}, {9, 60}, {16, 50}, {3, 50}, {5, 255},
};
static const WeatherChoice summerToFall5[] = {
    {12, 90}, {3, 80}, {17, 80}, {16, 50}, {5, 255},
};
static const WeatherChoice* summerToFall[6] = {
    summerToFall0, summerToFall1, summerToFall2, summerToFall3, summerToFallState4, summerToFall5,
};

static const WeatherChoice fallToWinter0[] = {
    {8, 80}, {1, 70}, {6, 60}, {7, 50}, {0, 255},
};
static const WeatherChoice fallToWinter1[] = {
    {10, 70}, {9, 60}, {11, 60}, {8, 60}, {6, 50}, {2, 50}, {1, 50}, {7, 50}, {0, 255},
};
static const WeatherChoice fallToWinter2[] = {
    {12, 60}, {8, 60}, {15, 60}, {11, 60}, {13, 60}, {14, 60}, {9, 50},
    {10, 50}, {2, 50}, {3, 50}, {4, 50}, {1, 50}, {7, 50}, {16, 255},
};
static const WeatherChoice fallToWinter3[] = {
    {15, 70}, {14, 70}, {11, 70}, {9, 60}, {12, 60}, {13, 60}, {10, 50},
    {2, 50}, {3, 50}, {4, 50}, {17, 50}, {16, 50}, {5, 255},
};
static const WeatherChoice fallToWinter4[] = {
    {12, 70}, {10, 70}, {9, 80}, {11, 60}, {2, 60}, {3, 50}, {15, 50},
    {14, 50}, {4, 50}, {16, 50}, {13, 255},
};
static const WeatherChoice fallToWinter5[] = {
    {12, 90}, {3, 80}, {17, 80}, {16, 50}, {5, 50}, {13, 255},
};
static const WeatherChoice* fallToWinter[6] = {
    fallToWinter0, fallToWinter1, fallToWinter2, fallToWinter3, fallToWinter4, fallToWinter5,
};

static const WeatherChoice winterToSpring0[] = {
    {8, 70}, {6, 70}, {1, 60}, {7, 50}, {0, 255},
};
static const WeatherChoice winterToSpring1[] = {
    {9, 70}, {8, 60}, {10, 60}, {11, 0}, {6, 60}, {1, 50}, {2, 50}, {7, 50}, {0, 255},
};
static const WeatherChoice winterToSpring2[] = {
    {8, 70}, {15, 0}, {14, 0}, {12, 60}, {9, 60}, {10, 60}, {11, 0},
    {13, 0}, {2, 50}, {7, 50}, {1, 50}, {4, 0}, {3, 50}, {16, 255},
};
static const WeatherChoice winterToSpring3[] = {
    {9, 80}, {2, 70}, {12, 70}, {13, 0}, {10, 60}, {4, 0}, {3, 50},
    {11, 0}, {14, 0}, {15, 0}, {16, 50}, {17, 50}, {5, 255},
};
static const WeatherChoice winterToSpring4[] = {
    {12, 70}, {14, 0}, {15, 0}, {10, 70}, {9, 60}, {2, 60}, {3, 50},
    {4, 0}, {11, 0}, {13, 0}, {16, 255},
};
static const WeatherChoice winterToSpring5[] = {
    {12, 95}, {3, 90}, {17, 50}, {16, 50}, {13, 0}, {5, 255},
};
static const WeatherChoice* winterToSpring[6] = {
    winterToSpring0, winterToSpring1, winterToSpring2,
    winterToSpring3, winterToSpring4, winterToSpring5,
};

static const WeatherChoice spring0[] = {
    {1, 70}, {6, 70}, {8, 70}, {7, 50}, {0, 255},
};
static const WeatherChoice spring1[] = {
    {1, 70}, {6, 70}, {9, 70}, {8, 70}, {10, 60}, {2, 60}, {7, 50}, {0, 255},
};
static const WeatherChoice spring2[] = {
    {9, 60}, {1, 60}, {8, 60}, {10, 60}, {12, 50}, {2, 50}, {3, 50}, {16, 50}, {7, 255},
};
static const WeatherChoice spring3[] = {
    {2, 70}, {9, 70}, {12, 70}, {10, 60}, {3, 60}, {17, 60}, {16, 50}, {5, 255},
};
static const WeatherChoice spring4[] = {
    {2, 60}, {9, 60}, {12, 60}, {15, 50}, {10, 50}, {14, 50}, {3, 255},
};
static const WeatherChoice spring5[] = {
    {12, 80}, {3, 80}, {16, 50}, {17, 60}, {5, 255},
};
static const WeatherChoice* spring[6] = {
    spring0, spring1, spring2, spring3, spring4, spring5,
};

static const WeatherChoice summer0[] = {
    {0, 80}, {7, 60}, {6, 60}, {1, 50}, {8, 255},
};
static const WeatherChoice summer1[] = {
    {0, 80}, {7, 60}, {6, 60}, {9, 60}, {1, 50}, {8, 50}, {2, 50}, {10, 255},
};
static const WeatherChoice summer2[] = {
    {7, 80}, {1, 60}, {9, 60}, {8, 50}, {2, 50}, {12, 50}, {10, 50}, {3, 50}, {16, 255},
};
static const WeatherChoice summer3[] = {
    {9, 80}, {2, 80}, {12, 70}, {10, 50}, {3, 50}, {17, 50}, {16, 50}, {5, 255},
};
static const WeatherChoice summer5[] = {
    {12, 90}, {3, 80}, {17, 50}, {16, 50}, {5, 255},
};
static const WeatherChoice* summer[6] = {
    summer0, summer1, summer2, summer3, summerState4, summer5,
};

static const WeatherChoice fall0[] = {
    {1, 70}, {8, 60}, {6, 50}, {7, 50}, {0, 255},
};
static const WeatherChoice fall1[] = {
    {1, 60}, {10, 60}, {9, 60}, {2, 50}, {8, 50}, {6, 50}, {7, 50}, {0, 255},
};
static const WeatherChoice fall2[] = {
    {1, 60}, {10, 60}, {3, 60}, {12, 60}, {16, 60}, {9, 50}, {8, 50}, {7, 50}, {2, 255},
};
static const WeatherChoice fall3[] = {
    {9, 70}, {17, 60}, {12, 60}, {2, 50}, {10, 50}, {3, 50}, {16, 50}, {5, 255},
};
static const WeatherChoice fall5[] = {
    {12, 80}, {3, 80}, {17, 50}, {16, 50}, {5, 255},
};
static const WeatherChoice* fall[6] = {
    fall0, fall1, fall2, fall3, fallState4, fall5,
};

static const WeatherChoice winter0[] = {
    {8, 80}, {1, 60}, {6, 60}, {7, 50}, {0, 255},
};
static const WeatherChoice winter1[] = {
    {2, 70}, {8, 70}, {11, 60}, {1, 50}, {9, 50}, {6, 50}, {7, 50}, {0, 50}, {10, 255},
};
static const WeatherChoice winter2[] = {
    {15, 70}, {8, 70}, {2, 70}, {1, 70}, {9, 70}, {11, 70}, {7, 70},
    {13, 50}, {14, 50}, {4, 50}, {10, 50}, {12, 50}, {3, 50}, {16, 255},
};
static const WeatherChoice winter3[] = {
    {2, 60}, {4, 60}, {9, 60}, {13, 60}, {15, 60}, {12, 60}, {11, 60},
    {10, 50}, {3, 50}, {14, 50}, {17, 50}, {16, 50}, {5, 255},
};
static const WeatherChoice winter4[] = {
    {2, 70}, {15, 70}, {11, 60}, {9, 60}, {4, 60}, {12, 50}, {14, 50},
    {3, 50}, {10, 50}, {13, 50}, {16, 255},
};
static const WeatherChoice* winter[6] = {
    winter0, winter1, winter2, winter3, winter4, winterState5,
};

extern const u8 lbl_8023E6D4[][4] = {
    {70, 50, 20, 30}, {70, 50, 20, 30}, {80, 60, 20, 30},
    {80, 60, 20, 30}, {95, 0, 0, 0},   {95, 0, 0, 0},
};

void GetWeatherTransition(Weather* self, s32* from, s32* to, f32* progress) {
    GameTime* clock = gClock;
    if (self->state == self->previous || self->transitionEnd < *clock) {
        *from = self->state;
        *to = self->state;
        *progress = 0.0f;
        return;
    }
    GameTime remaining = self->transitionEnd - *clock;
    *from = self->previous;
    *to = self->state;
    *progress =
        1.0f - (remaining.Minute() * 60 + remaining.Hour() * 3600 + remaining.Second()) / 3600.0f;
}

void ScheduleWeatherChanges(Weather* self, s32 phase) {
    ChooseWeatherForecast(self, phase);
    ScheduleWeatherChangeTimes(self, phase);
    self->firstForecast = Weather::NoForecast;
    self->secondForecast = Weather::NoForecast;
}

const WeatherChoice* GetSeasonalWeatherChoices(Weather* self) {
    switch (gClock->SeasonPhase()) {
    case 0:
    default:
        return spring[self->state];
    case 1:
        return springToSummer[self->state];
    case 2:
        return summer[self->state];
    case 3:
        return summerToFall[self->state];
    case 4:
        return fall[self->state];
    case 5:
        return fallToWinter[self->state];
    case 6:
        return winter[self->state];
    case 7:
        return winterToSpring[self->state];
    }
}

s32 RollWeatherChoice(const WeatherChoice* table, s32 forecast, u8 penalty) {
    const WeatherChoice* choices = table;
    for (;;) {
        s32 chance = choices->chance;
        if (choices->forecast == forecast) {
            chance -= penalty;
            if (chance < 0) {
                chance = 0;
            }
        }
        if (static_cast<u32>(chance) >= NextRandom() % 100) {
            return choices->forecast;
        }
        ++choices;
    }
}
}
