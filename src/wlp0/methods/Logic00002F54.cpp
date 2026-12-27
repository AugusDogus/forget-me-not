#include "dolphin/mtx.h"
#include "game/Field.h"
#include "wlp0/states/MiniCommon.h"
#include "wlp0/states/SceneTomb.h"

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
