#include "dolphin/mtx.h"
#include "game/Field.h"
#include "wlp0/states/MiniCommon.h"
#include "wlp0/states/SceneDrink.h"

#ifdef AWL_HOST
#include "game/SoundPlayback.h"
#include "wlp0/MiniCostume.h"
#include "wlp0/MiniScene.h"

typedef SceneDrink::Score DrinkScore;
typedef SceneDrink DrinkRound;
#else
struct DrinkCharacter {
    u8 data[0x4C];
    Vec position, direction;

    Vec* Position() {
        return &position;
    }

    Vec* Direction() {
        return &direction;
    }
};

struct DrinkScore {
    u32 stage;
    u32 total;
    u32 progress;
    u32 recent;
    u32 won;
    u32 reserved[2];
    u32 lastDrink;
    u32 effectDelay;
};

struct DrinkRound : SceneDrink {
    s32 step, opponent;
    DrinkCharacter* actors[2];
    void* host;
    void* extra;
    void* room;
    MiniCommon* timer;
    void* wait;
    void* overlay;
    void* camera;
    DrinkScore scores[2];
    u32 seconds, rate, count, previous, now;
    u32 elapsed, sinceDrink, interval, delta;
    u8 variant, mode;
    bool musicReady, musicStarted;
};
#endif

extern "C" {
extern const u32 lbl_1_rodata_180[];
u32 lbl_1_bss_0;
extern u32 padCopyStatus[];
#ifdef AWL_HOST
u32 GetDrinkPlayerAction(const DrinkPlayer*);
DrinkPlayer* ResetDrinkPlayerAngleStep(DrinkPlayer*, u32);
void SetDrinkPlayerExpression(DrinkPlayer*, s32);
s32 EnterDrinkPlayerState(DrinkPlayer*, s32);
f32 GetCharacterModelHeight(s32);
void CreateWorldEffect(EffectManager*, s32, Vec*, Vec*, Vec*, Vec*, f32);
u8 StopAllSongSequences(SoundControl*);
void sndSeqSpeed(u32, u16);

static inline u32 Elapsed(const TimerTask* timer) {
    return static_cast<u32>(timer->millis) + 100 * timer->tenths;
}
#else
extern void* gSoundManager;
extern void* gEffectManager;
u32 GetDrinkPlayerAction(DrinkCharacter*);
void ResetDrinkPlayerAngleStep(DrinkCharacter*, u32);
void SetDrinkPlayerExpression(DrinkCharacter*, s32);
void EnterDrinkPlayerState(DrinkCharacter*, s32);
f32 GetCharacterModelHeight(s32);
void CreateWorldEffect(void*, s32, Vec*, Vec*, const Vec*, const Vec*, f32);
void PlaySoundEffect(void*, s32, s32);
void PlaySoundSequence(void*, s32, s32, s32);
void* FindNextSongSequence(void*, s32, s32);
void StopAllSongSequences(void*);
void sndSeqSpeed(s32, s32);

static inline u32 Elapsed(MiniCommon* timer) {
    return (u32)Field<f32>(timer, 0x68) + 100 * Field<u32>(timer, 0x64);
}
#endif

static inline void Drink(DrinkRound* self, s32 index) {
    if (GetDrinkPlayerAction(self->actors[index]) != 6 && GetDrinkPlayerAction(self->actors[index]) != 7) {
        DrinkScore& score = self->scores[index];
        score.lastDrink = Elapsed(self->timer);
        ++score.recent;
        ++score.total;
        ++score.progress;
        if (score.effectDelay >= 20) {
            score.effectDelay = 0;
            s32 character = index ? self->opponent : 0;
            Vec offset = {0.0f, 0.0f, 0.0f};
            offset.y = 0.8f * GetCharacterModelHeight(character);
#ifdef AWL_HOST
            CreateWorldEffect(self->effects, 5, &self->actors[index]->position,
                              &self->actors[index]->direction, &offset, NULL, 0.0f);
#else
            CreateWorldEffect(gEffectManager, 5, self->actors[index]->Position(),
                        self->actors[index]->Direction(), &offset, 0, 0.0f);
#endif
        }
        SetDrinkPlayerExpression(self->actors[index], 1);
        if (score.progress >= lbl_1_rodata_180[score.stage]) {
            ++score.stage;
            score.progress = 0;
            if (score.stage == 5) {
                score.stage = 1;
                EnterDrinkPlayerState(self->actors[index], 6);
            } else {
                EnterDrinkPlayerState(self->actors[index], 3);
                PlaySoundEffect(gSoundManager, 0xD9, 0);
            }
        }
    }
}

static inline void SetInterval(DrinkRound* self) {
    self->interval = (999 - self->elapsed + self->rate) / self->rate;
}

void StartDrinkOpponent(DrinkRound* self, u8 variant, u8 mode) {
    self->seconds = 0;
    self->count = 0;
    self->now = self->previous = Elapsed(self->timer);
    self->elapsed = 0;
    self->sinceDrink = 0;
    switch (variant) {
    case 0:
        switch (mode) {
        case 0:
            self->rate = 5;
            break;
        case 1:
            self->rate = 8;
            break;
        case 2:
            self->rate = 4;
            break;
        }
        break;
    case 1:
        switch (mode) {
        case 0:
            self->rate = 7;
            break;
        case 1:
            self->rate = 10;
            break;
        case 2:
            self->rate = 6;
            break;
        }
        break;
    case 2:
        switch (mode) {
        case 0:
            self->rate = 9;
            break;
        case 1:
            self->rate = 11;
            break;
        case 2:
            self->rate = 8;
            break;
        }
        break;
    }
    SetInterval(self);
    Drink(self, 1);
    ++self->count;
}

static inline void UpdateRate(DrinkRound* self, u8 mode, u32 period, u32 initial, u32 late) {
    switch (mode) {
    case 0:
        break;
    case 1:
        if (self->seconds % period == 0) {
            self->rate = initial - self->seconds / period;
        }
        break;
    case 2:
        if (self->seconds >= 50) {
            self->rate = late;
        } else if (self->seconds >= 40) {
            self->rate = late - 1;
        }
        break;
    }
}

static inline void StopDrinking(DrinkRound* self, s32 index) {
    if (Elapsed(self->timer) - self->scores[index].lastDrink >= 3000) {
        SetDrinkPlayerExpression(self->actors[index], 0);
    }
}

void UpdateDrinkOpponent(DrinkRound* self, u8 variant, u8 mode) {
    self->now = Elapsed(self->timer);
    self->delta = self->now - self->previous;
    self->elapsed += self->now - self->previous;
    self->sinceDrink += self->now - self->previous;
    self->previous = self->now;
    if (self->elapsed >= 1000) {
        self->elapsed -= 1000;
        ++self->seconds;
        self->count = 0;
        switch (variant) {
        case 0:
            UpdateRate(self, mode, 9, 8, 7);
            break;
        case 1:
            UpdateRate(self, mode, 10, 10, 9);
            break;
        case 2:
            UpdateRate(self, mode, 11, 11, 11);
            break;
        }
        Drink(self, 1);
        ++self->count;
        SetInterval(self);
        self->sinceDrink = 0;
    } else if (self->sinceDrink > self->interval) {
        self->sinceDrink -= self->interval;
        if (self->count < self->rate) {
            Drink(self, 1);
            ++self->count;
        } else {
            StopDrinking(self, 1);
        }
    }
}

#ifdef AWL_HOST
static inline void SetTempo(SoundManager* audio, u16 speed) {
    SoundVoice* sequence = FindNextSongSequence(audio->voices, 0x13, NULL);
    if (sequence) sndSeqSpeed(sequence->handle, speed);
}
#else
static inline void SetTempo(void* audio, s32 speed) {
    void* sequence = FindNextSongSequence(Field<void*>(audio, 0x54), 0x13, 0);
    if (sequence) {
        sndSeqSpeed(Field<s32>(sequence, 0x18), speed);
    }
}
#endif

static inline void EnterDrinkState(SceneDrink* self, s32 state) {
    self->state = state;
    (self->*sceneDrinkTable[self->state].enter)();
}

s32 UpdateDrinkRound(DrinkRound* self, StateEvent*) {
    u32 buttons = padCopyStatus[2];
#ifdef AWL_HOST
    SoundManager* audio = gSoundManager;
#else
    void* audio = gSoundManager;
#endif
    if (self->musicReady && !self->musicStarted) {
        PlaySoundSequence(audio, 0x13, 0x7F, 0);
        SetTempo(audio, 0x100);
        self->musicStarted = true;
    }
    if (self->timer->state != 3) {
        s32 now = Elapsed(self->timer);
        ++self->scores[0].effectDelay;
        ++self->scores[1].effectDelay;
#ifdef AWL_HOST
        if (self->timer->limit - self->timer->seconds == 10) {
#else
        if (Field<u32>(self->timer, 0x58) - Field<u32>(self->timer, 0x60) == 10) {
#endif
            SetTempo(audio, 0x140);
        }
        if (now - lbl_1_bss_0 >= 500) {
            for (s32 i = 0; i < 2; ++i) {
                ResetDrinkPlayerAngleStep(self->actors[i], self->scores[i].recent);
                self->scores[i].recent = 0;
            }
            lbl_1_bss_0 = now;
        }
        UpdateDrinkOpponent(self, self->variant, self->mode);
        if (buttons & 0x100) {
            Drink(self, 0);
        } else {
            StopDrinking(self, 0);
            if (buttons & 0x1000) {
                EnterDrinkState(self, 1);
            }
        }
    } else {
#ifdef AWL_HOST
        StopAllSongSequences(audio->voices);
#else
        StopAllSongSequences(Field<void*>(audio, 0x54));
#endif
        self->musicStarted = false;
        EnterDrinkState(self, 5);
    }
    return 0;
}
}
