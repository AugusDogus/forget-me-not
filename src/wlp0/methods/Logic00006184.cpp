#include "game/Field.h"
#include "wlp0/states/SceneBoard.h"

#ifdef AWL_HOST
#include "game/SoundPlayback.h"
#include "wlp0/BoardDisplay.h"

extern "C" {
void BeginBoardTurn(SceneBoard*, bool);
u8 StopAllSoundEffects(SoundControl*);
u8 StopAllSongSequences(SoundControl*);

void BeginBlueBoardTurn(SceneBoard* self) { BeginBoardTurn(self, false); }

static void EndBoard(SceneBoard* self, bool timeout) {
    StopAllSoundEffects(gSoundManager->voices);
    StopAllSongSequences(gSoundManager->voices);
    if (timeout) PlaySoundEffect(gSoundManager, 0x109, NULL);
    self->musicStarted = false;
    self->display->SetTurn(0);
    SetSelectedBoardEdge(self->display, NULL);
    self->timer = 0;
    self->step = 0;
}

void BeginBoardTimeout(SceneBoard* self) { EndBoard(self, true); }
void BeginFullBoardResults(SceneBoard* self) { EndBoard(self, false); }
}
#else
extern "C" {
extern u8* gBoardConsole;
extern void* gBoardSearch;
extern void* gBoardGame;
extern void* gRuntimeState;
extern void* gSoundManager;
u8 GetBoardPlayerTime(const void*, u8);
u8 GetBoardPlayerScore(const void*, u8);
void SetBoardPlayerExpression(void*, s32);
void SetBoardSpriteEnabled(void*, u8);
void SetBoardCursorPlayer(void*, s32);
bool IsBoardFull(void*);
void StartBlueBoardMoveSearch(void*);
void PlaySoundEffect(void*, s32, s32);
void StopAllSoundEffects(void*);

static inline void EnterBoardState(SceneBoard* self, s32 state) {
    self->state = state;
    (self->*sceneBoardTable[self->state].enter)();
    Field<s32>(self, 0x1C) = self->state;
}

static inline void SetResult(bool won, s32 margin, bool timeout) {
    void* result = gRuntimeState;
    Field<bool>(result, 0x544) = won;
    Field<s32>(result, 0x548) = margin;
    Field<bool>(result, 0x545) = timeout;
    Field<bool>(result, 0x546) = Field<s32>(result, 0x548) == 0;
}

static inline void SetBoardMode(u8* display, s32 mode) {
    Field<s32>(display, 0x6C) = mode;
    if (Field<s32>(display, 0x6C) == 0) {
        SetBoardSpriteEnabled(display + 0x2DC, 0);
    }
}

static inline u32 SecondPlayerScore() {
    return GetBoardPlayerScore(gBoardConsole, 0);
}

void BeginBlueBoardTurn(SceneBoard* self) {
    Field<s32>(self, 0x28) = 0;
    StopAllSoundEffects(Field<void*>(gSoundManager, 0x54));
    PlaySoundEffect(gSoundManager, 0xC8, 0);
    SetBoardPlayerExpression(Field<void*>(self, 0x4C), 0);
    if (GetBoardPlayerTime(gBoardConsole, 0) <= 10) {
        SetBoardPlayerExpression(Field<void*>(self, 0x50), 2);
    } else {
        SetBoardPlayerExpression(Field<void*>(self, 0x50), 1);
    }
    SetBoardMode(gBoardConsole, 2);
    u8* display = gBoardConsole;
    SetBoardSpriteEnabled(display + 0x2DC, 1);
    SetBoardCursorPlayer(display + 0x2DC, 0);
    if (IsBoardFull(gBoardGame)) {
        u32 first = GetBoardPlayerScore(gBoardConsole, 1);
        u32 second = SecondPlayerScore();
        if (first > second) {
            SetBoardPlayerExpression(Field<void*>(self, 0x4C), 3);
            SetBoardPlayerExpression(Field<void*>(self, 0x50), 5);
            if (Field<bool>(self, 0x5C)) {
                SetResult(true, first - second, false);
            } else {
                SetResult(false, first - second, false);
            }
        } else if (first < second) {
            SetBoardPlayerExpression(Field<void*>(self, 0x4C), 5);
            SetBoardPlayerExpression(Field<void*>(self, 0x50), 3);
            if (Field<bool>(self, 0x5C)) {
                SetResult(false, second - first, false);
            } else {
                SetResult(true, second - first, false);
            }
        } else if (first == second) {
            SetBoardPlayerExpression(Field<void*>(self, 0x4C), 6);
            SetBoardPlayerExpression(Field<void*>(self, 0x50), 6);
            SetResult(true, 0, false);
        }
        EnterBoardState(self, 12);
    } else if (Field<bool>(self, 0x5C)) {
        StartBlueBoardMoveSearch(gBoardSearch);
    }
}

void SetSelectedBoardEdge(void*, void*);
void StopAllSongSequences(void*);

static inline void EndBoard(SceneBoard* self, bool playSound) {
    void* audio = gSoundManager;
    StopAllSoundEffects(Field<void*>(audio, 0x54));
    StopAllSongSequences(Field<void*>(audio, 0x54));
    if (playSound) {
        PlaySoundEffect(audio, 0x109, 0);
    }
    Field<bool>(self, 0x5E) = false;
    u8* display = gBoardConsole;
    Field<s32>(display, 0x6C) = 0;
    if (Field<s32>(display, 0x6C) == 0) {
        SetBoardSpriteEnabled(display + 0x2DC, 0);
    }
    SetSelectedBoardEdge(gBoardConsole, NULL);
    Field<s32>(self, 0x2C) = 0;
    Field<s32>(self, 0x28) = 0;
}

void BeginBoardTimeout(SceneBoard* self) {
    EndBoard(self, true);
}

void BeginFullBoardResults(SceneBoard* self) {
    EndBoard(self, false);
}
}
#endif
