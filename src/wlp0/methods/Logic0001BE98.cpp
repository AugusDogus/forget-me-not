#include "wlp0/BoardSearch.h"

extern "C" {
static inline void ResetMove(BoardMove* move) {
    DetachBoardMoveNode(move);
    move->used = 0;
    move->edge = NULL;
    move->conversionScore = 0;
    move->flags = 0;
    move->captureScore = 0;
}

s32 PreviewBoardLoop(Board*, BoardEdge*, bool);
s32 TestBoardPairCompletion(Board*, BoardEdge*, bool);

static inline void RecordMove(BoardSearchState* self, BoardEdge* edge) {
    BoardMove* taken;
    ListNode<BoardMove>* it = self->pending.head.next;
    while (it != self->pending.End()) {
        taken = it->value;
        it = it->next;
        if (*taken->edge->changed) {
            ResetMove(taken);
            --self->pending.count;
        }
    }
    BoardMove* move = self->temporary.Allocate();
    move->edge = edge;
    move->flags = *edge->flags;
    move->captureScore = *edge->captureScore;
    move->conversionScore = *edge->conversionScore;
    AppendBoardMove(&self->pending, move);
    ++self->pending.count;
}

static inline bool HasMarkedEdge(BoardVertex* current, BoardEdge* edge, u8 mark) {
    bool found = false;
    BoardVertex* vertex = edge->first;
    if (vertex == current) {
        vertex = edge->second;
    }
    for (s32 i = 0; i < vertex->count; ++i) {
        if (*vertex->edges[i]->marks[1] == mark) {
            found = true;
            break;
        }
    }
    return found;
}

bool CollectBoardLoopMoves(BoardSearchState* self, BoardEdge* previous,
                           BoardVertex* vertex, bool first) {
    BoardEdge* edge;
    s32 i;
    for (i = 0; i < vertex->count; ++i) {
        edge = vertex->edges[i];
        *edge->marks[2] = 1;
        if (!*edge->marks[1] && edge != previous) {
            if (first && (*edge->flags & 1) && (*edge->flags & 4)) {
                *edge->marks[1] = 1;
                CollectBoardLoopMoves(self, edge,
                                      edge->first == vertex ? edge->second : edge->first, first);
            } else if (!first && (*edge->flags & 2) && (*edge->flags & 4)) {
                *edge->marks[1] = 1;
                CollectBoardLoopMoves(self, edge,
                                      edge->first == vertex ? edge->second : edge->first, first);
            }
        }
    }
    for (i = 0; i < vertex->count; ++i) {
        edge = vertex->edges[i];
        if (*edge->flags == 0 && !*edge->changed) {
            if (HasMarkedEdge(vertex, edge, 1)) {
                if (PreviewBoardLoop(gBoardGame, edge, first) == 1) {
                    RecordMove(self, edge);
                }
                UndoSimulatedBoardMove(gBoardGame);
            }
        }
    }
    return true;
}

bool CollectBoardPairCompletions(BoardSearchState* self, BoardEdge* previous,
                                 BoardVertex* vertex, bool first) {
    BoardEdge* edge;
    s32 i;
    for (i = 0; i < vertex->count; ++i) {
        edge = vertex->edges[i];
        if (!*edge->marks[1] && edge != previous) {
            if (first && (*edge->flags & 1) && (*edge->flags & 4)) {
                *edge->marks[1] = 1;
                CollectBoardPairCompletions(self, edge,
                                            edge->first == vertex ? edge->second : edge->first, first);
            } else if (!first && (*edge->flags & 2) && (*edge->flags & 4)) {
                *edge->marks[1] = 1;
                CollectBoardPairCompletions(self, edge,
                                            edge->first == vertex ? edge->second : edge->first, first);
            }
        }
    }
    for (i = 0; i < vertex->count; ++i) {
        edge = vertex->edges[i];
        if (!*edge->marks[2] && *edge->flags == 0 && !*edge->changed) {
            if (HasMarkedEdge(vertex, edge, 2)) {
                if (TestBoardPairCompletion(gBoardGame, edge, first) == 1) {
                    RecordMove(self, edge);
                }
                UndoSimulatedBoardMove(gBoardGame);
            }
        }
    }
    return true;
}
}
