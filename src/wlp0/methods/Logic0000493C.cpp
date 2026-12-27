#include "game/Field.h"
#include "wlp0/BoardDisplay.h"
#include "wlp0/BoardSearch.h"
#include "wlp0/states/MiniStates8036F410.h"

struct SoundManager;
struct SoundControl;

struct BoardResult {
    bool won, timeout, tied;
    s32 margin;
};

extern "C" {
extern void* gRuntimeState;
extern SoundManager* gSoundManager;
u8 GetBoardPlayerTime(const BoardPlay*, bool);
u8 GetBoardPlayerScore(const BoardPlay*, bool);
void SetBoardPlayerTime(BoardPlay*, bool, u8);
void SetBoardPlayerExpression(MiniStates8036F410*, s32);
void SetBoardSpriteEnabled(BoardSprite*, u8);
bool IsBoardFull(Board*);
void StartRedBoardMoveSearch(BoardSearch*);
s32 PlaySoundEffect(SoundManager*, s32, s32);
u8 StopAllSoundEffects(SoundControl*);
f32 GetBoardCursorTop();
f32 GetBoardCursorBottom();
f32 GetBoardHalfHeightAtX(f32 x);

static inline void SetResult(bool won, s32 margin, bool timeout) {
    BoardResult& result = Field<BoardResult>(gRuntimeState, 0x544);
    result.won = won;
    result.margin = margin;
    result.timeout = timeout;
    result.tied = result.margin == 0;
}

static inline void SetBoardMode(BoardPlay* display, s32 mode) {
    display->turn = mode;
    if (display->turn == 0) {
        SetBoardSpriteEnabled(&display->cursor, 0);
    }
}

static inline void AdjustHeight(BoardCursorPosition& cursor) {
    f32 height = GetBoardHalfHeightAtX(cursor.x);
    if (cursor.y > 0.0f) {
        cursor.y = height;
    } else if (cursor.y < 0.0f) {
        cursor.y = -height;
    } else {
        cursor.y = 0.0f;
    }
    cursor.y += 16.0f;
}

void UpdateBoardPlayerTurn(BoardSceneState* self, bool first) {
    BoardCursorPosition cursor;
    f32 speed = 1.0f;
    GetBoardCursorPosition(gBoardConsole, &cursor);
    u32 held = padCopyStatus.held;
    u32 pressed = padCopyStatus.pressed;
    s8 stickX = padCopyStatus.stickX;
    s8 stickY = padCopyStatus.stickY;

    if (GetBoardPlayerTime(gBoardConsole, first) <= 10) {
        if (first) {
            SetBoardPlayerExpression(self->first, 2);
        } else {
            SetBoardPlayerExpression(self->second, 2);
        }
    }
    if (GetBoardPlayerTime(gBoardConsole, first) == 0) {
        if (first) {
            SetBoardPlayerExpression(self->first, 5);
            SetBoardPlayerExpression(self->second, 3);
        } else {
            SetBoardPlayerExpression(self->first, 3);
            SetBoardPlayerExpression(self->second, 5);
        }
        self->Enter(11);
        SetResult(false, 0, true);
        return;
    }
    if (pressed & 0x1000) {
        self->Enter(1);
    }
    if ((held & 0x100) && gBoardConsole->selected) {
        s32 move = PlayBoardMove(gBoardGame, gBoardConsole->selected, first);
        if (move == -1) {
            PlaySoundEffect(gSoundManager, 0x12A, 0);
            return;
        }
        SetBoardMode(gBoardConsole, 0);
        if (GetBoardPlayerTime(gBoardConsole, first) < 10) {
            SetBoardPlayerTime(gBoardConsole, first, 10);
        }
        if (move == 0) {
            PlaySoundEffect(gSoundManager, 3, 0);
            s32 next = 9;
            if (first)
                next = 10;
            self->Enter(next);
            return;
        }
        if (move == 1) {
            PlaySoundEffect(gSoundManager, 0xFB, 0);
            if (first) {
                SetBoardPlayerExpression(self->first, 3);
                SetBoardPlayerExpression(self->second, 4);
            } else {
                SetBoardPlayerExpression(self->second, 3);
                SetBoardPlayerExpression(self->first, 4);
            }
            ++self->step;
            return;
        }
    }

    if (held & 0x200) {
        speed = 2.0f;
    }
    f32 dx = 0.0f;
    f32 dy = 0.0f;
    if (stickX || stickY) {
        dx = stickX > 0 ? 3.0f * speed : -3.0f * speed;
        dy = stickY > 0 ? -3.0f * speed : 3.0f * speed;
    } else {
        if (held & 1)
            dx = -3.0f * speed;
        if (held & 2)
            dx = 3.0f * speed;
        if (held & 8)
            dy = -3.0f * speed;
        if (held & 4)
            dy = 3.0f * speed;
    }
    cursor.x += dx;
    cursor.y += dy;
    f32 top = GetBoardCursorTop();
    f32 bottom = GetBoardCursorBottom();
    if (dy <= 0.01f && dy >= -0.01f) {
        f32 edge = GetBoardHalfWidthAtY(cursor.y);
        if (cursor.x > edge) {
            AdjustHeight(cursor);
            edge = GetBoardHalfWidthAtY(cursor.y);
            if (cursor.x > edge)
                cursor.x = edge;
        } else if (cursor.x < -edge) {
            AdjustHeight(cursor);
            edge = -GetBoardHalfWidthAtY(cursor.y);
            if (cursor.x < edge)
                cursor.x = edge;
        }
    } else {
        if (cursor.y > bottom) {
            cursor.y = bottom;
        } else if (cursor.y < top) {
            cursor.y = top;
        }
        f32 edge = GetBoardHalfWidthAtY(cursor.y);
        if (cursor.x > edge) {
            cursor.x = edge;
        } else if (cursor.x < -edge) {
            cursor.x = -edge;
        }
    }
    BoardTriangle* region = FindBoardTriangleAtCursor(&cursor);
    if (region) {
        BoardEdge* selected = FindNearestBoardTriangleEdge(region, &cursor);
        SetSelectedBoardEdge(gBoardConsole, selected);
        SetBoardCursorPosition(gBoardConsole, &cursor);
    }
}

static inline u32 SecondPlayerScore() {
    return GetBoardPlayerScore(gBoardConsole, false);
}

void BeginRedBoardTurn(BoardSceneState* self) {
    self->step = 0;
    StopAllSoundEffects(Field<SoundControl*>(gSoundManager, 0x54));
    PlaySoundEffect(gSoundManager, 0xC8, 0);
    SetBoardPlayerExpression(self->second, 0);
    if (GetBoardPlayerTime(gBoardConsole, true) <= 10) {
        SetBoardPlayerExpression(self->first, 2);
    } else {
        SetBoardPlayerExpression(self->first, 1);
    }
    SetBoardMode(gBoardConsole, 1);
    BoardPlay* display = gBoardConsole;
    SetBoardSpriteEnabled(&display->cursor, 1);
    SetBoardCursorPlayer(&display->cursor, true);
    if (IsBoardFull(gBoardGame)) {
        u32 first = GetBoardPlayerScore(gBoardConsole, true);
        u32 second = SecondPlayerScore();
        if (first > second) {
            SetBoardPlayerExpression(self->first, 3);
            SetBoardPlayerExpression(self->second, 5);
            if (self->playerFirst) {
                SetResult(true, first - second, false);
            } else {
                SetResult(false, first - second, false);
            }
        } else if (first < second) {
            SetBoardPlayerExpression(self->first, 5);
            SetBoardPlayerExpression(self->second, 3);
            if (self->playerFirst) {
                SetResult(false, second - first, false);
            } else {
                SetResult(true, second - first, false);
            }
        } else if (first == second) {
            SetBoardPlayerExpression(self->first, 6);
            SetBoardPlayerExpression(self->second, 6);
            SetResult(true, 0, false);
        }
        self->Enter(12);
    } else if (!self->playerFirst) {
        StartRedBoardMoveSearch(gBoardSearch);
    }
}
}
