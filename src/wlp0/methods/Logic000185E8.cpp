#include "game/Field.h"
#include "game/Task.h"
#include "wlp0/BoardSearch.h"
#include "wlp0/states/MiniStates8037A77C.h"

#ifdef AWL_HOST
#include "game/SoundPlayback.h"
#include "wlp0/BoardDisplay.h"
#else
struct BoardControl : Task {
    BoardControl(bool variant);
    ~BoardControl();
    s32 BeginUpdate(u32);
    s32 Draw(u32) { return 0; }
    u8 data[0x18];
};
#endif
struct TutorialMove {
    bool first;
    s32 board;
    s32 index;
};

struct BoardLocation {
    s32 x;
    s32 y;
};

extern "C" {
#ifndef AWL_HOST
extern u8* gBoardConsole;
extern void* gSoundManager;
#endif
extern const TutorialMove lbl_1_rodata_618[16] = {
    {true, 0, 3},  {false, 1, 4}, {true, 1, 5},  {false, 0, 7},
    {true, 2, 4},  {false, 2, 4}, {false, 0, 8}, {true, 0, 4},
    {false, 1, 1}, {true, 1, 6},  {false, 2, 5}, {true, 1, 11},
    {false, 0, 0}, {true, 2, 0},  {false, 1, 0}, {true, 2, 10},
};
extern const BoardLocation lbl_1_rodata_6E4[5] = {
    {8, 2}, {0, 1}, {1, 1}, {7, 1}, {9, 1},
};

#ifdef AWL_HOST
bool IsMinigameDialoguePaused();
bool IsMinigameDialogueIdle();
void ResumePausedMinigameDialogue();
u8 StopAllSoundEffects(SoundControl*);

void UpdateBoardTutorialDialogue(BoardTutorial* self) {
    if (IsMinigameDialoguePaused()) {
        ResumePausedMinigameDialogue();
        gBoardConsole->SetTurn(3);
    }
    if (IsMinigameDialogueIdle()) {
        ++self->dialogue;
        self->Enter(BoardTutorial::Dialogue);
    }
}

static void AdvanceMove(BoardTutorial* self) {
    if (self->move < 3 || (self->move >= 6 && self->move < 14)) {
        ++self->move;
        self->Enter(BoardTutorial::ShowCursor);
    } else {
        UpdateBoardTutorialDialogue(self);
    }
}

void ShowBoardTutorialPlayerCursor(BoardTutorial* self) {
    self->frames = 0;
    const bool first = lbl_1_rodata_618[self->move].first;
    gBoardConsole->SetTurn(first ? 1 : 2);
    gBoardConsole->cursor.enabled = true;
    SetBoardCursorPlayer(&gBoardConsole->cursor, first);
}

void MoveBoardTutorialCursorToEdge(BoardTutorial* self) {
    const TutorialMove& move = lbl_1_rodata_618[self->move];
    // Tutorial indices count playable edges, excluding the holes in each row.
    s32 index = 0;
    for (s32 i = 0; i < 37; ++i) {
        BoardEdge* edge = GetBoardEdge(gBoardGame, move.board, i);
        if (edge && index++ == move.index) {
            gBoardConsole->target = edge;
            EnterBoardDisplayState(gBoardConsole, 7);
            return;
        }
    }
}

s32 FinishBoardTutorialCursorMove(BoardTutorial* self, StateEvent*) {
    if (gBoardConsole->state == 0) {
        if (self->move == 4) UpdateBoardTutorialDialogue(self);
        else self->Enter(BoardTutorial::PlayMove);
    }
    return 0;
}

void PlayBoardTutorialMove(BoardTutorial* self) {
    const s32 result = PlayBoardMove(gBoardGame, gBoardConsole->selected,
                                     gBoardConsole->cursor.player == 0);
    self->moveAccepted = result != -1;
    if (self->moveAccepted) {
        PlaySoundEffect(gSoundManager, 3, NULL);
        gBoardConsole->SetTurn(0);
        if (result == 1) {
            EnterBoardDisplayState(gBoardConsole, 6);
            PlaySoundEffect(gSoundManager, 0xFB, NULL);
        }
    } else {
        self->frames = 0;
        StopAllSoundEffects(gSoundManager->voices);
        PlaySoundEffect(gSoundManager, 0x12A, NULL);
    }
}

s32 AdvanceBoardTutorialMove(BoardTutorial* self, StateEvent*) {
    if (self->moveAccepted) {
        if (gBoardConsole->state == 0) AdvanceMove(self);
    } else {
        if (self->frames > 30) {
            AdvanceMove(self);
        } else if (self->frames == 30 || self->frames == 15) {
            StopAllSoundEffects(gSoundManager->voices);
            if (self->frames == 15) PlaySoundEffect(gSoundManager, 0x12A, NULL);
        }
        ++self->frames;
    }
    return 0;
}

void StartBoardTutorialCellFlash(BoardTutorial* self) {
    const BoardLocation& cell = lbl_1_rodata_6E4[self->cell];
    gBoardConsole->index = cell.x;
    gBoardConsole->count = cell.y;
    EnterBoardDisplayState(gBoardConsole, 8);
}
}
#else
s32 EnterBoardControlState(BoardControl*, s32);
void ResumePausedMinigameDialogue();
bool IsMinigameDialoguePaused();
bool IsMinigameDialogueIdle();
void SetBoardSpriteEnabled(void*, u8);
void SetBoardCursorPlayer(void*, bool);
s32 EnterBoardDisplayState(void*, s32);
void PlaySoundEffect(void*, s32, s32);
void StopAllSoundEffects(void*);
}

BoardControl::BoardControl(bool variant) {
    Field<s32>(this, 0x4C) = 0;
    ResetBoardGame(gBoardGame);
    Field<u32>(this, 0x50) = 0;
    Field<u32>(this, 0x54) = 0;
    Field<u32>(this, 0x58) = 0;
    Field<bool>(this, 0x60) = true;
    Field<bool>(this, 0x61) = variant;
    EnterBoardControlState(this, Field<s32>(this, 0x4C));
}

BoardControl::~BoardControl() {}

static inline void SetDisplay(s32 state) {
    u8* board = gBoardConsole;
    Field<s32>(board, 0x6C) = state;
    if (Field<s32>(board, 0x6C) == 0) {
        SetBoardSpriteEnabled(board + 0x2DC, 0);
    }
}

static inline void ShowPlayer(bool first) {
    u8* board = gBoardConsole;
    SetBoardSpriteEnabled(board + 0x2DC, 1);
    SetBoardCursorPlayer(board + 0x2DC, first);
}

static inline void Enter(MiniStates8037A77C* self, s32 state) {
    self->state = state;
    (self->*miniStates8037A77CTable[self->state].enter)();
}

static inline void UpdateBoard(MiniStates8037A77C* self) {
    if (IsMinigameDialoguePaused()) {
        ResumePausedMinigameDialogue();
        SetDisplay(3);
    }
    if (IsMinigameDialogueIdle()) {
        ++Field<u32>(self, 0x54);
        Enter(self, 2);
    }
}

static inline void AdvanceMove(MiniStates8037A77C* self) {
    switch (Field<s32>(self, 0x50)) {
    case 0:
    case 1:
    case 2:
        ++Field<s32>(self, 0x50);
        Enter(self, 3);
        break;
    case 3:
    case 4:
    case 5:
        UpdateBoard(self);
        break;
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
        ++Field<s32>(self, 0x50);
        Enter(self, 3);
        break;
    case 14:
    case 15:
        UpdateBoard(self);
        break;
    }
}

extern "C" {
void ShowBoardTutorialPlayerCursor(MiniStates8037A77C* self) {
    Field<u32>(self, 0x5C) = 0;
    if (lbl_1_rodata_618[Field<s32>(self, 0x50)].first) {
        SetDisplay(1);
        ShowPlayer(true);
    } else {
        SetDisplay(2);
        ShowPlayer(false);
    }
}

static inline BoardEdge* FindEdge(s32 index, s32 board) {
    BoardEdge* edge;
    s32 found = 0;
    s32 i = 0;
    for (;;) {
        while (!(edge = &boardEdges[board][i])->first || !edge->second) {
            ++i;
        }
        if (found == index) {
            return edge;
        }
        ++found;
        ++i;
    }
}

void MoveBoardTutorialCursorToEdge(MiniStates8037A77C* self) {
    BoardEdge* edge = FindEdge(lbl_1_rodata_618[Field<s32>(self, 0x50)].index,
                               lbl_1_rodata_618[Field<s32>(self, 0x50)].board);
    u8* display = gBoardConsole;
    Field<BoardEdge*>(display, 0x60) = edge;
    EnterBoardDisplayState(display, 7);
}

s32 FinishBoardTutorialCursorMove(MiniStates8037A77C* self, StateEvent*) {
    if (Field<s32>(gBoardConsole, 0x4C) == 0) {
        if (Field<u32>(self, 0x50) == 4) {
            UpdateBoard(self);
        } else {
            Enter(self, 5);
        }
    }
    return 0;
}

void PlayBoardTutorialMove(MiniStates8037A77C* self) {
    s32 result = PlayBoardMove(gBoardGame, Field<BoardEdge*>(gBoardConsole, 0x5C),
                            Field<s32>(gBoardConsole, 0x374) == 0);
    if (result != -1) {
        PlaySoundEffect(gSoundManager, 3, 0);
        Field<bool>(self, 0x60) = true;
        SetDisplay(0);
        if (result == 1) {
            EnterBoardDisplayState(gBoardConsole, 6);
            PlaySoundEffect(gSoundManager, 0xFB, 0);
        }
    } else {
        Field<bool>(self, 0x60) = false;
        Field<u32>(self, 0x5C) = 0;
        StopAllSoundEffects(Field<void*>(gSoundManager, 0x54));
        PlaySoundEffect(gSoundManager, 0x12A, 0);
    }
}

s32 AdvanceBoardTutorialMove(MiniStates8037A77C* self, StateEvent*) {
    if (Field<bool>(self, 0x60)) {
        if (Field<s32>(gBoardConsole, 0x4C) == 0) {
            AdvanceMove(self);
        }
    } else {
        u32 frames = Field<u32>(self, 0x5C);
        if (frames > 30) {
            AdvanceMove(self);
        } else if (frames == 30) {
            StopAllSoundEffects(Field<void*>(gSoundManager, 0x54));
        } else if (frames == 15) {
            StopAllSoundEffects(Field<void*>(gSoundManager, 0x54));
            PlaySoundEffect(gSoundManager, 0x12A, 0);
        }
        ++Field<u32>(self, 0x5C);
    }
    return 0;
}

void StartBoardTutorialCellFlash(MiniStates8037A77C* self) {
    s32 x = lbl_1_rodata_6E4[Field<s32>(self, 0x58)].x;
    s32 y = lbl_1_rodata_6E4[Field<s32>(self, 0x58)].y;
    u8* display = gBoardConsole;
    Field<s32>(display, 0xA8) = x;
    Field<s32>(display, 0xAC) = y;
    EnterBoardDisplayState(display, 8);
}
}
#endif
