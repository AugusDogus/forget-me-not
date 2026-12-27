#include "game/Random.h"
#include "wlp0/BoardSearch.h"

extern "C" {
void ClearBoardMoveList(IntrusiveList<BoardMove>*);
s32 MeasureBoardChainLength(BoardSearchState*, BoardEdge*, bool);

// The board's random index lower bound is stored in initialized data.
#ifdef __MWERKS__
#pragma push
#pragma section data_type ".data" ".data"
#endif
s32 lbl_1_data_23AC = 0;
#ifdef __MWERKS__
#pragma pop
#endif

static inline void ResetPool(BoardSearchState* self) {
    self->temporary.cursor = 0;
    for (s32 i = 0; i < 90; ++i) {
        BoardMove* base = self->temporary.links;
        DetachBoardMoveNode(&base[i]);
        self->temporary.links[i].used = 0;
        self->temporary.links[i].edge = NULL;
        self->temporary.links[i].conversionScore = 0;
        self->temporary.links[i].flags = 0;
        self->temporary.links[i].captureScore = 0;
    }
}

static inline void AppendChoice(BoardSearchState* self, BoardEdge* edge) {
    BoardMove* move = self->temporary.Allocate();
    move->edge = edge;
    AppendBoardMove(&self->pending, move);
    ++self->pending.count;
}

void ChooseBestBoardMove(BoardSearchState* self) {
    UpdateBoardEdgeWeights(self);
    IntrusiveList<BoardMove>& moves = self->moves[0].list;
    ListNode<BoardMove>* movesEnd = &moves.tail;
    for (ListNode<BoardMove>* it = moves.head.next; it != movesEnd; it = it->next) {
        BoardMove* move = it->value;
        if (*move->edge->result != 2) {
            *move->edge->moveScore = move->captureScore + move->conversionScore;
        } else {
            *move->edge->moveScore = (move->captureScore + move->conversionScore) * 2;
        }
    }

    IntrusiveList<BoardMove>& counters = self->moves[1].list;
    ListNode<BoardMove>* countersEnd = &counters.tail;
    for (ListNode<BoardMove>* it = counters.head.next; it != countersEnd; it = it->next) {
        BoardMove* move = it->value;
        *move->edge->counterScore = move->captureScore + move->conversionScore;
    }

    IntrusiveList<BoardPair>& pairs = self->pairs[0].list;
    ListNode<BoardPair>* pairsEnd = &pairs.tail;
    for (ListNode<BoardPair>* it = pairs.head.next; it != pairsEnd; it = it->next) {
        BoardPair* pair = it->value;
        if (*pair->first->result != 2) {
            *pair->first->pairScore = pair->captureScore + pair->conversionScore;
        }
        if (*pair->second->result != 2) {
            *pair->second->pairScore = pair->captureScore + pair->conversionScore;
        }
    }

    IntrusiveList<BoardPair>& counterPairs = self->pairs[1].list;
    ListNode<BoardPair>* counterPairsEnd = &counterPairs.tail;
    for (ListNode<BoardPair>* it = counterPairs.head.next; it != counterPairsEnd; it = it->next) {
        BoardPair* pair = it->value;
        if (*pair->first->result != 2) {
            *pair->first->counterPairScore = pair->captureScore + pair->conversionScore;
        }
        if (*pair->second->result != 2) {
            *pair->second->counterPairScore = pair->captureScore + pair->conversionScore;
        }
    }

    s32 board;
    s32 i;
    u16 best = 0;
    ClearBoardMoveList(&self->pending);
    self->pending.count = 0;
    ResetPool(self);
    for (board = 0; board < 3; ++board) {
        for (i = 0; i < 37; ++i) {
            BoardEdge* edge = GetUnclaimedBoardEdge(gBoardGame, board, i);
            if (edge != NULL) {
                *edge->pathLength = MeasureBoardChainLength(self, edge, self->red);
                s32 turn = gBoardGame->turns;
                s32 bonus = 10;
                if (turn > 40) {
                    bonus = 0;
                }
                s32 weight;
                if (turn <= 20) {
                    weight = 20;
                } else if (turn <= 40) {
                    weight = 5;
                } else {
                    weight = 0;
                }
                *edge->weightedScore =
                    bonus * *edge->pathLength +
                    30 * (*edge->moveScore + *edge->pairScore) +
                    20 * *edge->counterScore + 20 * *edge->counterPairScore +
                    weight * edge->weight;
                if (best < *edge->weightedScore) {
                    best = *edge->weightedScore;
                    ClearBoardMoveList(&self->pending);
                    ResetPool(self);
                    self->pending.count = 0;
                    AppendChoice(self, edge);
                } else if (best == *edge->weightedScore) {
                    AppendChoice(self, edge);
                }
            }
        }
    }

    s32 count = self->pending.count;
    if (count == 1) {
        self->selected = self->pending.head.next->value->edge;
    } else {
        s32 lower = lbl_1_data_23AC;
        u32 roll = NextRandom();
        s32 upper = count - 1;
        s32 index = lower + roll % (upper - lower + 1);
        ListNode<BoardMove>* it = self->pending.head.next;
        for (s32 i = 0; i < index; ++i) {
            it = it->next;
        }
        self->selected = it->value->edge;
    }
    ClearBoardMoveList(&self->pending);
    self->pending.count = 0;
    ResetPool(self);
}
}
