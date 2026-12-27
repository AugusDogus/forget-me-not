#include "game/Task.h"
#include "game/Agc.h"
#include "game/State.h"
#include "dolphin/os.h"
#include "wlp0/BoardSearch.h"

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
