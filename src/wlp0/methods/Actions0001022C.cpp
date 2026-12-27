#include "wlp0/BoardDisplay.h"
#include "wlp0/BoardSearch.h"
#include "wlp0/states/ObjectSyoDrink.h"

#ifdef AWL_HOST
#include "wlp0/MiniCostume.h"
typedef DrinkGuide DrinkGuideMove;
#else
struct DrinkGuideMove : ObjectSyoDrink {
    u8 costume[0x44];
    u8 motion[0x20C - 0x104];
};
#endif

extern "C" {
void __construct_array(void*, void (*)(void*, s32), void (*)(void*, s32), s32, s32);
void ConstructBoardCell(void*, s32);
void DestroyBoardCell(void*, s32);
void InitializeBoardVertices();
void ConnectBoardEdges();
void LinkBoardTriangles();
void ClearBoardTriangleOwners();
void ClearBoardTriangleDisplayFlags();
void ClearBoardEdgeStates();
void ClearBoardEdgeDisplayFlags();
void ClearBoardEdgeSearchResults();
void ClearAllBoardEdgeMarks();
void ClearBoardEdgeCaptureScores();
void ClearBoardMoveScores();
void ClearBoardMovePairScores();
void ClearBoardEdgePathLengths();
void ClearBoardCountermoveScores();
void ClearBoardCountermovePairScores();
void ClearBoardWeightedMoveScores();
void ChangeMotionSequence(void*, const void*);
void UpdateMotionSequence(void*);
extern s32 boardVertexIndices[64];
extern BoardVertex boardVertices[37];
#ifndef AWL_HOST
extern const void* drinkMotionSequences[4];
#endif
void* memset(void*, int, u32);

void StartDrinkGuideStandingMotion(DrinkGuideMove* self) {
#ifdef AWL_HOST
    ChangeMotionSequence(&self->motion, drinkMotionSequences[2]);
#else
    ChangeMotionSequence(self->motion, drinkMotionSequences[2]);
#endif
}

s32 UpdateDrinkGuideStandingMotion(DrinkGuideMove* self, StateEvent*) {
#ifdef AWL_HOST
    UpdateMotionSequence(&self->motion);
#else
    UpdateMotionSequence(self->motion);
#endif
    return 0;
}

BoardGrid* ConstructBoardGrid(BoardGrid* self) {
    __construct_array(self, ConstructBoardCell, DestroyBoardCell, sizeof(BoardCell), 54);
    ResetBoardGrid(self);
    return self;
}

void GetBoardCursorPosition(BoardPlay* self, BoardCursorPosition* position) {
    self->cursor.GetPosition(*position);
}

void SetSelectedBoardEdge(BoardPlay* self, BoardEdge* edge) {
    if (self->selected) {
        *self->selected->display &= ~4;
        *self->selected->display |= 8;
    }
    self->selected = edge;
    if (self->selected && !*self->selected->flags) {
        *self->selected->display |= 12;
    }
}

void EnterBoardDisplayIdle(BoardPlay* self) {
    self->phase = 0;
    self->overlay.enabled = false;
}

void ClearBoardPlayData() {
    ClearBoardTriangleVisitFlags();
    ClearBoardTriangleOwners();
    ClearBoardTriangleDisplayFlags();
    ClearBoardEdgeStates();
    ClearBoardEdgeDisplayFlags();
    ClearBoardEdgeChangeFlags();
    ClearAllBoardEdgeMarks();
    ClearBoardEdgeCaptureScores();
    ClearBoardEdgeConversionScores();
    ClearBoardMoveScores();
    ClearBoardMovePairScores();
    ClearBoardEdgePathLengths();
    ClearBoardCountermoveScores();
    ClearBoardCountermovePairScores();
    ClearBoardWeightedMoveScores();
    ClearBoardEdgeSearchResults();
}

void InitializeBoardGraph() {
    memset(boardVertexIndices, -1, sizeof(boardVertexIndices));
    memset(boardVertices, 0, sizeof(boardVertices));
    memset(boardEdges, 0, sizeof(boardEdges));
    memset(boardTriangles, 0, sizeof(boardTriangles));
    ClearBoardPlayData();
    InitializeBoardVertices();
    ConnectBoardEdges();
    LinkBoardTriangles();
}
}
