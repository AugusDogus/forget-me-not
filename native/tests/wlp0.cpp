#include "game/Memory.h"
#include "wlp0/BoardSearch.h"

#include <cstdarg>
#include <cstdio>
#include <iostream>
#include <memory>
#include <stdexcept>

// Like the search callbacks, inspect the task through its state prefix.
struct BoardSearch : BoardSearchState {};
Board* gBoardGame;
BoardSearch* gBoardSearch;
Task* CreateBoardSearchTask();
extern "C" {
void InitializeBoardGraph();
void StartRedBoardMoveSearch(BoardSearchState*);
void StartBlueBoardMoveSearch(BoardSearchState*);
bool IsBoardFull(Board*);

// Advance the search budget on every clock read to exercise resumable scans.
u32 __OSBusClock = 162000000;
unsigned long OSGetTick() {
    static u32 ticks;
    return ticks += 10000;
}
void OSReport(const char* format, ...) {
    va_list args;
    va_start(args, format);
    std::vfprintf(stderr, format, args);
    va_end(args);
}
void AwlGameDeleteArray(void* object) { ::operator delete[](object); }
void AwlGameDelete(void* object) { ::operator delete(object); }
}

void* operator new(size_t bytes, const char*, long) throw() {
    return ::operator new(bytes, std::nothrow);
}
void* operator new[](size_t bytes, const char*, long) throw() {
    return ::operator new[](bytes, std::nothrow);
}

namespace {
void check(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}

void checkGraph(Board& board) {
    int edges = 0;
    for (int d = 0; d < 3; ++d) {
        for (int i = 0; i < 37; ++i) {
            auto& edge = boardEdges[d][i];
            auto* expected = edge.first && edge.second ? &edge : nullptr;
            check(GetBoardEdge(&board, d, i) == expected &&
                      GetUnclaimedBoardEdge(&board, d, i) == expected,
                  "Board edge lookup disagrees with the graph");
            if (expected) ++edges;
        }
    }
    check(edges == 90, "Unexpected playable edge count");
}

void checkCapture(Board& board, BoardTriangle& cell, bool red) {
    ResetBoardGame(&board);
    board.red = red;
    board.scores[0] = board.scores[1] = 0;
    const u32 player = red ? 1 : 2;
    check(PlayBoardMove(&board, cell.edges[0], red) == 0 &&
              PlayBoardMove(&board, cell.edges[1], red) == 0,
          "An open path captured a cell");
    check(board.Preview(cell.edges[2], red) == 1 && *cell.owner == player &&
              board.scores[player - 1] == 1 && board.history.size == 1,
          "Capture preview did not score and save the cell");
    UndoSimulatedBoardMove(&board);
    check(!*cell.owner && !board.history.size && !board.scores[0] && !board.scores[1],
          "Undo left a simulated capture in the board");
    check(PlayBoardMove(&board, cell.edges[2], red) == 1 && *cell.owner == player &&
              *cell.display == (16 | player) && board.path.Begin() == board.path.End(),
          "Committed capture did not update the display and clear the path");
}

void checkSearch(Board& board) {
    ResetBoardGame(&board);
    std::unique_ptr<Task> task(CreateBoardSearchTask());
    check(task && gBoardSearch && !gBoardSearch->selected && !gBoardSearch->state,
          "Search task did not start idle");
    for (int turn = 0; turn < 90 && !IsBoardFull(&board); ++turn) {
        const bool red = turn % 2 == 0;
        if (red) StartRedBoardMoveSearch(gBoardSearch);
        else StartBlueBoardMoveSearch(gBoardSearch);
        check(gBoardSearch->red == red && gBoardSearch->state == 8,
              "Search did not start the opponent scan");
        for (int i = 0; i < 128 && gBoardSearch->state; ++i) task->BeginUpdate(0);
        auto* edge = gBoardSearch->selected;
        check(!gBoardSearch->state && edge && !*edge->flags && !board.history.size,
              "Search failed to select a legal edge or left a simulation active");
        check(PlayBoardMove(&board, edge, red) >= 0 && board.turns == turn + 1,
              "Selected move failed to advance the turn");
    }
    check(IsBoardFull(&board) && board.turns > 0, "Automated match did not finish");
}
} // namespace

int main() try {
    InitializeBoardGraph();
    {
        Board board;
        check(gBoardGame == &board && board.history.stack && !board.history.size,
              "Board constructor did not initialize the history");
        checkGraph(board);
        int cells = 0;
        for (auto& row : boardTriangles) {
            for (auto& cell : row) {
                if (!cell.edges[0] || !cell.edges[1] || !cell.edges[2]) continue;
                checkCapture(board, cell, true);
                checkCapture(board, cell, false);
                ++cells;
            }
        }
        check(cells == 54, "Unexpected playable cell count");
        checkSearch(board);
        check(!gBoardSearch, "Search task registration survived destruction");
    }
    check(!gBoardGame, "Board registration survived destruction");
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}
