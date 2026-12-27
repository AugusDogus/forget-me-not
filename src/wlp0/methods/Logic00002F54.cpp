#include "dolphin/mtx.h"
#include "game/Field.h"
#include "wlp0/states/MiniCommon.h"
#include "wlp0/states/SceneTomb.h"

#ifdef AWL_HOST
#include "game/RuntimeState.h"
#include "game/SoundPlayback.h"
#include "wlp0/MiniScene.h"
#include "wlp0/states/ObjectSyoMini.h"

extern "C" {
s32 EnterTombSceneState(SceneTomb*, s32);
s32 EnterTombPlayerState(ObjectSyoMini*, s32);
u8 StopAllSoundEffects(SoundControl*);
u8 StopAllSongSequences(SoundControl*);
void sndSeqSpeed(s32, s32);
void CreateWorldEffect(EffectManager*, s32, Vec*, Vec*, Vec*, Vec*, f32);
extern u32 padCopyStatus[];

static void SetTombTempo(s32 speed) {
    SoundVoice* voice = FindNextSongSequence(gSoundManager->voices, 0x12, NULL);
    if (voice) sndSeqSpeed(voice->handle, speed);
}

s32 UpdateTombGameplay(SceneTomb* self, StateEvent*) {
    const u32 buttons = padCopyStatus[2];
    if (self->musicReady && !self->musicStarted) {
        PlaySoundSequence(gSoundManager, 0x12, 0x7F, NULL);
        SetTombTempo(0x100);
        self->musicStarted = true;
    }
    TimerTask* timer = self->timer;
    SyoMini* actor = self->actor;
    if (timer->state != 3) {
        if (timer->limit - timer->seconds == 10) SetTombTempo(0x140);
        if (actor->state == 3) StopAllSoundEffects(gSoundManager->voices);
        if (self->score < actor->steps) {
            if (actor->state != 5) {
                if (self->strokes >= 30) {
                    self->strokes = 0;
                    EnterTombPlayerState(actor, 5);
                } else if (buttons & 0x100) {
                    if (actor->state == 3) {
                        EnterTombPlayerState(actor, 4);
                        PlaySoundEffect(gSoundManager, 0xC3, NULL);
                        ++self->score;
                    }
                    if (++self->strokes >= 20) {
                        Vec up = {0.0f, 1.0f, 0.0f};
                        CreateWorldEffect(self->effects, 5, &actor->position, &actor->direction,
                                          &up, NULL, 0.0f);
                    }
                }
            }
            if (buttons & 0x1000) EnterTombSceneState(self, 1);
            return 0;
        }
    }
    const bool success = timer->state != 3;
    EnterTombPlayerState(actor, 3);
    if (success) EnterMinigameTimerState(timer, 0);
    gRuntimeState->field544 = success;
    StopAllSongSequences(gSoundManager->voices);
    self->musicStarted = false;
    EnterTombSceneState(self, success ? 8 : 7);
    return 0;
}
}
#else
struct TombActor {
    u8 pad[0x4C];
    Vec pos, dir;

    Vec* Pos() {
        return &pos;
    }

    Vec* Dir() {
        return &dir;
    }
};

extern "C" {
void PlaySoundSequence(void*, s32, s32, s32);
void PlaySoundEffect(void*, s32, s32);
void* FindNextSongSequence(void*, s32, s32);
void StopAllSoundEffects(void*);
void StopAllSongSequences(void*);
void sndSeqSpeed(s32, s32);
void EnterTombPlayerState(void*, s32);
s32 EnterMinigameTimerState(MiniCommon*, s32);
void CreateWorldEffect(void*, s32, Vec*, Vec*, const Vec*, const Vec*, f32);
extern u32 padCopyStatus[];
extern u8* gRuntimeState;
extern void* gSoundManager;
extern void* gEffectManager;

static inline void SetTempo(void* audio, s32 speed) {
    void* sequence = FindNextSongSequence(Field<void*>(audio, 0x54), 0x12, 0);
    if (sequence) {
        sndSeqSpeed(Field<s32>(sequence, 0x18), speed);
    }
}

static inline void EnterTombState(SceneTomb* self, s32 state) {
    self->state = state;
    (self->*sceneTombTable[self->state].enter)();
}

s32 UpdateTombGameplay(SceneTomb* self, StateEvent*) {
    u32 buttons = padCopyStatus[2];
    void* audio = gSoundManager;
    if (Field<bool>(self, 0x40) && !Field<bool>(self, 0x41)) {
        PlaySoundSequence(audio, 0x12, 0x7F, 0);
        SetTempo(audio, 0x100);
        Field<bool>(self, 0x41) = true;
    }
    MiniCommon* timer = Field<MiniCommon*>(self, 0x34);
    if (timer->state != 3) {
        if (Field<u32>(timer, 0x58) - Field<u32>(timer, 0x60) == 10) {
            SetTempo(audio, 0x140);
        }
        if (Field<s32>(Field<void*>(self, 0x24), 0xBC) == 3) {
            StopAllSoundEffects(Field<void*>(audio, 0x54));
        }
        if (Field<u32>(self, 0x1C) < 50) {
            if (Field<s32>(Field<void*>(self, 0x24), 0xBC) != 5) {
                if (Field<u32>(self, 0x20) >= 30) {
                    Field<u32>(self, 0x20) = 0;
                    EnterTombPlayerState(Field<void*>(self, 0x24), 5);
                } else if (buttons & 0x100) {
                    if (Field<s32>(Field<void*>(self, 0x24), 0xBC) == 3) {
                        EnterTombPlayerState(Field<void*>(self, 0x24), 4);
                        PlaySoundEffect(audio, 0xC3, 0);
                        ++Field<u32>(self, 0x1C);
                    }
                    ++Field<u32>(self, 0x20);
                    if (Field<u32>(self, 0x20) >= 20) {
                        Vec up = {0.0f, 1.0f, 0.0f};
                        CreateWorldEffect(gEffectManager, 5, Field<TombActor*>(self, 0x24)->Pos(),
                                    Field<TombActor*>(self, 0x24)->Dir(), &up, 0, 0.0f);
                    }
                }
            }
            if (buttons & 0x1000) {
                EnterTombState(self, 1);
            }
        } else {
            EnterTombPlayerState(Field<void*>(self, 0x24), 3);
            EnterMinigameTimerState(Field<MiniCommon*>(self, 0x34), 0);
            gRuntimeState[0x544] = 1;
            StopAllSongSequences(Field<void*>(audio, 0x54));
            Field<bool>(self, 0x41) = false;
            EnterTombState(self, 8);
        }
    } else {
        EnterTombPlayerState(Field<void*>(self, 0x24), 3);
        gRuntimeState[0x544] = 0;
        StopAllSongSequences(Field<void*>(audio, 0x54));
        Field<bool>(self, 0x41) = false;
        EnterTombState(self, 7);
    }
    return 0;
}
}
#endif
