#include "wlp0/BoardSearch.h"

extern "C" {
void ClearBoardEdgeSearchResults();
void ClearBoardMoveScores();
void ClearBoardMovePairScores();
void ClearBoardEdgePathLengths();
void ClearBoardCountermoveScores();
void ClearBoardCountermovePairScores();
void ClearBoardWeightedMoveScores();
void SaveBoardSnapshot(Board*);
void RestoreBoardSnapshot(Board*);
s32 EnterBoardSearchState(BoardSearchState*, s32);
void* memset(void*, int, u32);

s32 SimulateBoardEdgePlacement(Board* self, BoardEdge* edge, bool first) {
    self->simulate = true;
    SaveBoardSnapshot(self);
    if (*edge->flags != 0) {
        return -1;
    }
    self->red = first;
    if (self->red) {
        *edge->flags = 5;
    } else {
        *edge->flags = 6;
    }
    if (!FindBoardLoop(self, edge)) {
        ClearBoardEdgeList(&self->path);
        ResetBoardEdgePool(&self->pathPool);
        return 0;
    }
    ClearBoardEdgeList(&self->path);
    ResetBoardEdgePool(&self->pathPool);
    return 1;
}

void UndoSimulatedBoardMove(Board* self) {
    RestoreBoardSnapshot(self);
}

void StartRedBoardMoveSearch(BoardSearchState* self) {
    ClearBoardMoveScores();
    ClearBoardMovePairScores();
    ClearBoardEdgePathLengths();
    ClearBoardCountermoveScores();
    ClearBoardCountermovePairScores();
    ClearBoardWeightedMoveScores();
    ClearBoardEdgeSearchResults();
    self->selected = NULL;
    self->red = true;
    EnterBoardSearchState(self, 8);
}

void StartBlueBoardMoveSearch(BoardSearchState* self) {
    ClearBoardMoveScores();
    ClearBoardMovePairScores();
    ClearBoardEdgePathLengths();
    ClearBoardCountermoveScores();
    ClearBoardCountermovePairScores();
    ClearBoardWeightedMoveScores();
    ClearBoardEdgeSearchResults();
    self->selected = NULL;
    self->red = false;
    EnterBoardSearchState(self, 8);
}

void BeginOpponentBoardEdgeScan(BoardSearchState* self) {
    self->moves[1].maximum = 0;
    memset(self->progress, 0, sizeof(self->progress));
    ClearBoardEdgeConversionScores();
    ClearBoardEdgeChangeFlags();
    ClearBoardEdgeMarkLayer(1);
    ClearBoardEdgeMarkLayer(2);
}
}
