#include "game/Task.h"
#include "game/Agc.h"
#include "game/State.h"
#include "dolphin/os.h"
#include "wlp0/BoardSearch.h"

#ifdef AWL_HOST
#include "wlp0/BoardDisplay.h"

extern "C" {
extern BoardKey lbl_1_data_1764, lbl_1_data_176C, lbl_1_data_1774;
extern BoardKey boardOverlayKeys[], boardTileSpriteKeys[], boardEdgeSpriteKeys[];
extern const u32 labelWhite, labelTransparent, labelBlack;
void OSInitStopwatch(void*, const char*);
void OSStartStopwatch(void*);
s32 UpdateBoardDisplay(BoardPlay*, StateEvent*);
s32 DrawBoardDisplay(BoardPlay*);
}

BoardPiece::BoardPiece(bool face)
    : BoardSprite(face ? boardTileSpriteKeys : boardEdgeSpriteKeys, face ? 511.0f : 510.0f),
      index(0), previous(0), flags(NULL) {}

BoardScore::BoardScore()
    : BoardSprite(&lbl_1_data_1774, 512.0f), text(0, labelWhite, labelTransparent) {
    seconds[0] = seconds[1] = 60;
    points[0] = points[1] = 0;
    color[0] = color[1] = labelBlack;
}

BoardPlay::BoardPlay(bool first)
    : Singleton(this), phase(0), cell(0), timer(0), selected(NULL), target(NULL),
      destination(), turn(0), left(false), up(false), fast(false), elapsed(0.0f),
      index(0), count(0), flags(0), background(&lbl_1_data_1764, 1023.0f),
      panel(&lbl_1_data_176C, 512.0f), overlay(boardOverlayKeys, 480.0f) {
    ResetBoardGrid(&grid);
    EnterBoardDisplayState(this, 0);
    OSInitStopwatch(stopwatch, "time");
    OSStartStopwatch(stopwatch);
    score.label[0] = first ? 0 : 22;
    score.label[1] = first ? 23 : 0;
}

s32 BoardPlay::BeginUpdate(u32) { return UpdateBoardDisplay(this, NULL); }
s32 BoardPlay::Draw(u32) { return DrawBoardDisplay(this); }
#else
struct BoardConsole;
extern "C" {
extern BoardConsole* gBoardConsole;
s32 EnterBoardDisplayState(BoardConsole*, s32);
void OSInitStopwatch(void*, const char*);
void OSStartStopwatch(void*);
}

struct Backdrop {
    Backdrop();
    u8 sprite[0x98];
};

struct Panel {
    Panel();
    u8 sprite[0x98];
};

struct Scoreboard {
    Scoreboard();
    u8 sprite[0xE4];
    s32 label[2];
    u32 color[2];
    u8 points[2];
    u8 seconds[2];
};

struct Cursor {
    Cursor();
    u8 sprite[0x9C];
};

struct Grid {
    Grid();
    u8 cells[0x8EBC - 0x380];
};

struct Overlay {
    Overlay();
    u8 sprite[0x98];
};

struct BoardConsole : Task, Singleton<BoardConsole, &gBoardConsole> {
    BoardConsole(bool first);
    virtual ~BoardConsole();
    s32 BeginUpdate(u32 events);
    s32 Draw(u32 events);
    s32 state;
    u32 phase, cell, timer;
    BoardEdge* selected;
    u8 field60[0x12];
    bool fast;
    f32 elapsed;
    u8 stopwatch[0x30];
    u32 index, count, flags;
    Backdrop background;
    Panel panel;
    Scoreboard score;
    Cursor cursor;
    u8 field378[8];
    Grid grid;
    Overlay overlay;
};

BoardConsole::BoardConsole(bool first) : Singleton(this), state(0), selected(0) {
    EnterBoardDisplayState(this, state);
    fast = false;
    OSInitStopwatch(stopwatch, "time");
    OSStartStopwatch(stopwatch);
    elapsed = 0.0f;
    if (first) {
        score.label[0] = 0;
        score.label[1] = 23;
    } else {
        score.label[0] = 22;
        score.label[1] = 0;
    }
}

struct BoardConsoleState : StateObject<0x4C> {
    s32 EnterBoardDisplayIdle();
    s32 fn_1_12438(StateEvent*);
    s32 ShowBoardPauseOverlay();
    s32 BlinkBoardPauseOverlay(StateEvent*);
    s32 ResumeBoardDisplay();
    s32 fn_1_12570(StateEvent*);
    s32 ShowBoardStartOverlay();
    s32 UpdateBoardStartOverlay(StateEvent*);
    s32 ShowBoardTimeoutOverlay();
    s32 UpdateBoardTimeoutOverlay(StateEvent*);
    s32 ShowBoardCompletionOverlay();
    s32 UpdateBoardCompletionOverlay(StateEvent*);
    s32 BeginBoardCaptureReveal();
    s32 UpdateBoardCaptureReveal(StateEvent*);
    s32 BeginBoardCursorMove();
    s32 UpdateBoardCursorMove(StateEvent*);
    s32 BeginBoardTileBlink();
    s32 UpdateBoardTileBlink(StateEvent*);
};
#endif
Agc boardSpriteAtlas;

StateEntry<BoardConsoleState, 2> boardDisplayStates[] = {
    {&BoardConsoleState::EnterBoardDisplayIdle, {&BoardConsoleState::fn_1_12438}},
    {&BoardConsoleState::ShowBoardPauseOverlay, {&BoardConsoleState::BlinkBoardPauseOverlay}},
    {&BoardConsoleState::ResumeBoardDisplay, {&BoardConsoleState::fn_1_12570}},
    {&BoardConsoleState::ShowBoardStartOverlay, {&BoardConsoleState::UpdateBoardStartOverlay}},
    {&BoardConsoleState::ShowBoardTimeoutOverlay, {&BoardConsoleState::UpdateBoardTimeoutOverlay}},
    {&BoardConsoleState::ShowBoardCompletionOverlay, {&BoardConsoleState::UpdateBoardCompletionOverlay}},
    {&BoardConsoleState::BeginBoardCaptureReveal, {&BoardConsoleState::UpdateBoardCaptureReveal}},
    {&BoardConsoleState::BeginBoardCursorMove, {&BoardConsoleState::UpdateBoardCursorMove}},
    {&BoardConsoleState::BeginBoardTileBlink, {&BoardConsoleState::UpdateBoardTileBlink}},
};

extern "C" {
void InitializeBoardHistory(BoardHistory*, BoardSnapshot*);
void SearchBoardBorders(Board*, BoardEdge*);
void FillBoardEdgeMarkLayer(s32, s32);
}

Board::Board() : Singleton<Board, &gBoardGame>(this) {
    history.stack = NULL;
    history.size = 0;
    simulate = false;
    InitializeBoardHistory(&history, NULL);
    ResetBoardGame(this);
}

extern "C" void ResetBoardEdgePool(EdgePool* pool) {
    EdgeLink* link;
    pool->cursor = 0;
    for (s32 i = 0; i < 90; ++i) {
        link = &pool->links[i];
        link->Detach();
        link->used = 0;
        link->edge = NULL;
    }
}

extern "C" s32 PlayBoardMove(Board* self, BoardEdge* edge, bool first) {
    self->simulate = false;
    if (*edge->flags != 0) {
        return -1;
    }
    ++self->turns;
    self->red = first;
    if (self->red) {
        *edge->flags = 5;
        *edge->display = 9;
    } else {
        *edge->flags = 6;
        *edge->display = 10;
    }
    if (FindBoardLoop(self, edge) == 0) {
        self->path.ClearLinks();
        self->pathPool.Clear();
        return 0;
    }
    for (ListNode<EdgeLink>* node = self->path.Begin(); node != self->path.End();
         node = node->next) {
        if (self->red) {
            *node->value->edge->flags |= 13;
        } else {
            *node->value->edge->flags |= 14;
        }
    }
    ResolveBoardCapture(self);
    SearchBoardBorders(self, edge);
    self->path.ClearLinks();
    self->pathPool.Clear();
    return 1;
}

extern "C" bool IsBoardFull(Board*) {
    BoardEdge* edge;
    for (s32 board = 0; board < 3; ++board) {
        for (s32 i = 0; i < 37; ++i) {
            edge = &boardEdges[board][i];
            if (edge->first && edge->second && *edge->flags == 0) {
                return false;
            }
        }
    }
    return true;
}

extern "C" void SearchBoardBorders(Board* self, BoardEdge* edge) {
    OSReport("SearchBorder Begin\n\n");
    ClearBoardTriangleVisitFlags();
    ClearBoardEdgeMarkLayer(0);
    FillBoardEdgeMarkLayer(1, 1);
    self->inner.ClearLinks();
    self->outer.ClearLinks();
    self->innerPool.Clear();
    self->outerPool.Clear();
    *edge->display |= 4;
    OSReport("Search Border: begin:%5.2f,%5.2f end:%5.2f,%5.2f\n", edge->first->point->x,
             edge->first->point->y, edge->second->point->x, edge->second->point->y);
    if (self->red) {
        if (edge->faces[0] && *edge->faces[0]->owner == 1) {
            TraceBoardBorderFace(self, edge->faces[0], edge, self->red);
        } else if (edge->faces[1] && *edge->faces[1]->owner == 1) {
            TraceBoardBorderFace(self, edge->faces[1], edge, self->red);
        }
    } else {
        if (edge->faces[0] && *edge->faces[0]->owner == 2) {
            TraceBoardBorderFace(self, edge->faces[0], edge, self->red);
        } else if (edge->faces[1] && *edge->faces[1]->owner == 2) {
            TraceBoardBorderFace(self, edge->faces[1], edge, self->red);
        }
    }
    OSReport("SearchBorder End\n\n");
}
