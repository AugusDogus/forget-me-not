#include "game/Field.h"
#include "wlp0/states/SceneBoard.h"

#ifdef AWL_HOST
#include "game/SoundPlayback.h"
#include "wlp0/BoardDisplay.h"
#include "wlp0/BoardSearch.h"

BoardEdge* CompletedBoardSearch();
extern "C" {
void UpdateBoardPlayerTurn(SceneBoard*, bool);
u8 GetBoardPlayerTime(const BoardPlay*, bool);
void SetBoardPlayerTime(BoardPlay*, bool, u8);
void SetBoardPlayerExpression(MiniStates8036F410*, s32);
}

template <bool first> s32 UpdateBoardTurn(SceneBoard* self, StateEvent*) {
    BoardPlay* display = self->display;
    const s32 next = first ? 10 : 9;
    if (self->playerFirst == first) {
        if (self->step == 0) {
            UpdateBoardPlayerTurn(self, first);
        } else if (self->step == 1) {
            EnterBoardDisplayState(display, 6);
            ++self->step;
        } else if (display->state == 0) {
            self->Enter(next);
        }
        return 0;
    }

    switch (self->step) {
    case 0:
        if (BoardEdge* edge = CompletedBoardSearch()) {
            display->target = edge;
            EnterBoardDisplayState(display, 7);
            ++self->step;
        }
        break;
    case 1:
        if (display->state == 0 && display->selected) {
            const s32 move = PlayBoardMove(self->game, display->selected, first);
            if (move == -1) {
                PlaySoundEffect(gSoundManager, 0x12A, NULL);
                break;
            }
            display->SetTurn(0);
            if (GetBoardPlayerTime(display, first) < 10) SetBoardPlayerTime(display, first, 10);
            if (move == 0) {
                PlaySoundEffect(gSoundManager, 3, NULL);
                self->Enter(next);
            } else {
                PlaySoundEffect(gSoundManager, 0xFB, NULL);
                ++self->step;
                SetBoardPlayerExpression(first ? self->first : self->second, 3);
                SetBoardPlayerExpression(first ? self->second : self->first, 4);
            }
        }
        break;
    case 2:
        EnterBoardDisplayState(display, 6);
        ++self->step;
        break;
    case 3:
        if (display->state == 0) self->Enter(next);
        break;
    }
    return 0;
}
#else
extern "C" {
extern u8* gBoardConsole;
extern void* gBoardSearch;
extern void* gBoardGame;
extern void* gSoundManager;
void UpdateBoardPlayerTurn(SceneBoard*, u8);
void EnterBoardDisplayState(void*, s32);
u8 GetBoardPlayerTime(const void*, u8);
void SetBoardPlayerTime(void*, u8, u8);
void SetBoardPlayerExpression(void*, s32);
void SetBoardSpriteEnabled(void*, u8);
s32 PlayBoardMove(void*, void*, u8);
void PlaySoundEffect(void*, s32, s32);
}

static inline void EnterBoardState(SceneBoard* self, s32 state) {
    self->state = state;
    (self->*sceneBoardTable[self->state].enter)();
    Field<s32>(self, 0x1C) = self->state;
}

static inline void SetBoardMode(u8* display, s32 mode) {
    Field<s32>(display, 0x6C) = mode;
    if (Field<s32>(display, 0x6C) == 0) {
        SetBoardSpriteEnabled(display + 0x2DC, 0);
    }
}

template <bool first> s32 UpdateBoardTurn(SceneBoard* self, StateEvent*) {
    s32 step = Field<s32>(self, 0x28);
    const s32 next = first ? 10 : 9;
    if (first ? Field<bool>(self, 0x5C) : !Field<bool>(self, 0x5C)) {
        switch (step) {
        case 0:
            UpdateBoardPlayerTurn(self, first);
            break;
        case 1:
            EnterBoardDisplayState(gBoardConsole, 6);
            ++Field<s32>(self, 0x28);
            break;
        case 2:
            if (Field<s32>(gBoardConsole, 0x4C) == 0) {
                EnterBoardState(self, next);
            }
            break;
        }
    } else {
        switch (step) {
        case 0:
            if (Field<s32>(gBoardSearch, 0x4C) == 0) {
                u8* display = gBoardConsole;
                Field<void*>(display, 0x60) = Field<void*>(gBoardSearch, 0x68);
                EnterBoardDisplayState(display, 7);
                ++Field<s32>(self, 0x28);
            }
            break;
        case 1:
            if (Field<s32>(gBoardConsole, 0x4C) == 0) {
                void* selection = Field<void*>(gBoardConsole, 0x5C);
                if (!selection)
                    break;
                s32 move = PlayBoardMove(gBoardGame, selection, first);
                if (move == -1) {
                    PlaySoundEffect(gSoundManager, 0x12A, 0);
                    break;
                }
                SetBoardMode(gBoardConsole, 0);
                if (GetBoardPlayerTime(gBoardConsole, first) < 10) {
                    SetBoardPlayerTime(gBoardConsole, first, 10);
                }
                if (move == 0) {
                    PlaySoundEffect(gSoundManager, 3, 0);
                    EnterBoardState(self, next);
                } else if (move == 1) {
                    PlaySoundEffect(gSoundManager, 0xFB, 0);
                    ++Field<s32>(self, 0x28);
                    SetBoardPlayerExpression(Field<void*>(self, first ? 0x4C : 0x50), 3);
                    SetBoardPlayerExpression(Field<void*>(self, first ? 0x50 : 0x4C), 4);
                }
            }
            break;
        case 2:
            EnterBoardDisplayState(gBoardConsole, 6);
            ++Field<s32>(self, 0x28);
            break;
        case 3:
            if (Field<s32>(gBoardConsole, 0x4C) == 0) {
                EnterBoardState(self, next);
            }
            break;
        }
    }
    return 0;
}
#endif
template s32 UpdateBoardTurn<true>(SceneBoard*, StateEvent*);
template s32 UpdateBoardTurn<false>(SceneBoard*, StateEvent*);
