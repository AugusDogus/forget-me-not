#include "game/Field.h"
#include "wlp0/BoardSearch.h"

extern "C" {
void ClearBoardPlayData();

f32 GetBoardCursorTop() {
    return -152.0f;
}

f32 GetBoardCursorBottom() {
    return 184.0f;
}

void ResetBoardGame(Board* board) {
    ClearBoardPlayData();
#ifdef AWL_HOST
    board->red = false;
    board->scores[0] = board->scores[1] = 0;
#endif
    board->turns = 0;
    board->testing = false;
}

s32 FindBoardLoop(Board* board, BoardEdge* edge) {
    ClearBoardEdgeMarkLayer(0);
    BoardLoop& loop = board->loop;
    loop.origin = edge;
    loop.start = edge->first;
    loop.end = edge->second;
    return TraceBoardLoop(board, edge, loop.end);
}

s32 CheckOpponentEnclosureAtFace(Board* board, BoardTriangle* face, BoardEdge* from, u8 red) {
    if (face == NULL) {
        return 1;
    }
    if (face->edges[0] != from && !CheckOpponentEnclosureAtEdge(board, face->edges[0], face, red)) {
        return 0;
    }
    if (face->edges[1] != from && !CheckOpponentEnclosureAtEdge(board, face->edges[1], face, red)) {
        return 0;
    }
    if (face->edges[2] != from && !CheckOpponentEnclosureAtEdge(board, face->edges[2], face, red)) {
        return 0;
    }
    return 1;
}

u8 IsBoardEdgeAtFixedQ(Board*, const BoardEdge* edge) {
    return edge->first->point->q == edge->second->point->q;
}

u8 IsBoardEdgeAtFixedR(Board*, const BoardEdge* edge) {
    return edge->first->point->r == edge->second->point->r;
}

u8 IsBoardEdgeAtFixedS(Board*, const BoardEdge* edge) {
    return edge->first->point->s == edge->second->point->s;
}
}
