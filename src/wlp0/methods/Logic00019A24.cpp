#include "game/Task.h"
#include "wlp0/BoardSearch.h"
#ifdef AWL_HOST
#include "game/Memory.h"
#endif

// The constructor initializes the two players' lists and pools individually.
struct BoardSearch : Task, Singleton<BoardSearch, &gBoardSearch> {
    BoardSearch();
    virtual ~BoardSearch();
    virtual s32 BeginUpdate(u32);
    virtual s32 Draw(u32);
    s32 state;
    s32 previous;
    u8 groupWeights[18];
    BoardEdge* selected;
    s32 progress[8];
    u8 field8C;
    bool red;
    u32 longest;
    u32 depth;
    MoveList<BoardMove> ownMoves;
    LinkPool<BoardMove, 90> ownMovePool;
    u32 ownMoveMaximum;
    MoveList<BoardMove> opponentMoves;
    LinkPool<BoardMove, 90> opponentMovePool;
    u32 opponentMoveMaximum;
    MoveList<BoardPair> ownPairs;
    LinkPool<BoardPair, 8100> ownPairPool;
    u32 ownPairMaximum;
    MoveList<BoardPair> opponentPairs;
    LinkPool<BoardPair, 8100> opponentPairPool;
    u32 opponentPairMaximum;
    MoveList<BoardPair> pairsC;
    LinkPool<BoardPair, 8100> pairPoolC;
    LinkPool<BoardMove, 90> temporary;
    MoveList<BoardMove> listA, listB, listC, listD, pending;

    void ClearPending() {
        pending.ClearLinks();
        pending.field30 = 0;
        pending.count = 0;
    }

    void ClearTemporary() {
        ClearPending();
        listA.Clear();
        listB.Clear();
        listC.Clear();
        listD.Clear();
        temporary.Clear();
    }
};

extern "C" {
void* memset(void*, int, u32);
void InitializeBoardMoveSearch(BoardSearch*);
s32 EnterBoardSearchState(BoardSearch*, s32);
void ClearBoardEdgeCaptureScores();
}

BoardSearch::BoardSearch()
    : Singleton<BoardSearch, &gBoardSearch>(this), state(0), selected(NULL), field8C(0), red(true) {
    InitializeBoardMoveSearch(this);
    EnterBoardSearchState(this, state);
}

#ifdef AWL_HOST
// Allocate and destroy the full native pools in the TU that defines them.
BoardSearch::~BoardSearch() {}

BoardEdge* CompletedBoardSearch() {
    return gBoardSearch->state == 0 ? gBoardSearch->selected : NULL;
}

Task* CreateBoardSearchTask() {
    return new ("SceneBoard.cpp", 267) BoardSearch;
}
#endif

extern "C" void BeginOpponentBoardMoveSearch(BoardSearch* self) {
    self->opponentMoveMaximum = 0;
    memset(self->progress, 0, sizeof(self->progress));
    ClearBoardEdgeConversionScores();
    ClearBoardEdgeChangeFlags();
    ClearBoardEdgeMarkLayer(1);
    ClearBoardEdgeMarkLayer(2);
    self->opponentMoves.Clear();
    self->opponentMovePool.Clear();
    self->ClearTemporary();
}

extern "C" void BeginOpponentBoardPairSearch(BoardSearch* self) {
    self->opponentPairMaximum = 0;
    memset(self->progress, 0, sizeof(self->progress));
    ClearBoardEdgeMarkLayer(0);
    ClearBoardEdgeMarkLayer(1);
    ClearBoardEdgeMarkLayer(2);
    ClearBoardEdgeCaptureScores();
    ClearBoardEdgeConversionScores();
    ClearBoardEdgeChangeFlags();
    self->opponentPairs.Clear();
    self->opponentPairPool.Clear();
    self->ClearPending();
}

extern "C" void BeginOwnBoardMoveSearch(BoardSearch* self) {
    self->ownMoveMaximum = 0;
    memset(self->progress, 0, sizeof(self->progress));
    ClearBoardEdgeChangeFlags();
    ClearBoardEdgeMarkLayer(1);
    ClearBoardEdgeMarkLayer(2);
    self->ownMoves.Clear();
    self->ownMovePool.Clear();
    self->ClearTemporary();
}

extern "C" void BeginOwnBoardPairSearch(BoardSearch* self) {
    self->ownPairMaximum = 0;
    memset(self->progress, 0, sizeof(self->progress));
    ClearBoardEdgeChangeFlags();
    ClearBoardEdgeMarkLayer(1);
    ClearBoardEdgeMarkLayer(2);
    self->ownPairs.Clear();
    self->ownPairPool.Clear();
    self->ClearPending();
}
