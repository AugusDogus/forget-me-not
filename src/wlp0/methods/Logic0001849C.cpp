#include "wlp0/BoardSearch.h"

extern "C" {
BoardEdge* GetBoardEdge(Board*, s32 board, s32 index) {
    if (!boardEdges[board][index].first || !boardEdges[board][index].second) {
        return NULL;
    }
    return &boardEdges[board][index];
}

BoardEdge* GetUnclaimedBoardEdge(Board*, s32 board, s32 index) {
    if (!boardEdges[board][index].first || !boardEdges[board][index].second ||
        *boardEdges[board][index].flags != 0) {
        return NULL;
    }
    return &boardEdges[board][index];
}
}
