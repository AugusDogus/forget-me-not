#include "dolphin/os.h"
#include "game/State.h"
#include "game/Task.h"
#include "wlp0/BoardSearch.h"

// The search callbacks index the two players' result sets by side.
struct BoardSearch : BoardSearchState {
    void ResetPendingMoves() {
        pending.ClearLinks();
        pending.field30 = 0;
        pending.count = 0;
        temporary.Clear();
    }
};

// Dolphin stores the bus frequency in low memory.
#ifdef AWL_HOST
static const volatile u32* const busClock = &__OSBusClock;
#else
static const volatile u32* const busClock = reinterpret_cast<const volatile u32*>(0x800000F8);
#endif

extern "C" StateEntry<BoardSearch, 2> lbl_1_data_2274[];

static inline bool SearchTimedOut(u32 start) {
    return (OSGetTick() - start) / ((*busClock / 4) / 1000) > 20.0f;
}

static inline void FinishSearch(BoardSearch* self) {
    self->previous = self->state;
    self->state = 12;
    (self->*lbl_1_data_2274[self->state].enter)();
}

template <bool Opponent> s32 SearchMoves(BoardSearch* self, StateEvent*) {
    u32 start = OSGetTick();
    s32 row = self->progress[0];
    s32 column = self->progress[1];
    ClearBoardEdgeMarkLayer(1);
    for (;;) {
        if (column >= 37) {
            ++row;
            column = 0;
            if (row >= 3) {
                ListNode<BoardMove>* node = self->moves[Opponent].list.Begin();
                while (node != self->moves[Opponent].list.End()) {
                    BoardMove* move = node->value;
                    node = node->next;
                    if (*move->edge->changed) {
                        move->Reset();
                        --self->moves[Opponent].list.count;
                    }
                }
                FinishSearch(self);
                return 1;
            }
        }
        BoardEdge* edge = GetBoardEdge(gBoardGame, row, column);
        if (edge != NULL && SearchSingleBoardMoves(self, edge, Opponent ? !self->red : self->red)) {
            for (ListNode<BoardMove>* node = self->pending.Begin(); node != self->pending.End();
                 node = node->next) {
                BoardMove* source = node->value;
                BoardMove* move = self->moves[Opponent].pool.Allocate();
                move->edge = source->edge;
                move->flags = source->flags;
                move->captureScore = source->captureScore;
                move->conversionScore = source->conversionScore;
                self->moves[Opponent].Append(move);
            }
            self->ResetPendingMoves();
        }
        ++column;
        if (Opponent) {
            self->progress[0] = row;
            self->progress[1] = column;
        }
        if (SearchTimedOut(start)) {
            break;
        }
    }
    self->progress[0] = row;
    self->progress[1] = column;
    return 0;
}

template s32 SearchMoves<true>(BoardSearch*, StateEvent*);
template s32 SearchMoves<false>(BoardSearch*, StateEvent*);

template <bool Opponent> s32 SearchPairs(BoardSearch* self, StateEvent*) {
    u32 start = OSGetTick();
    BoardEdge* edge;
    s32 row = self->progress[0];
    s32 column = self->progress[1];
    ClearBoardEdgeMarkLayer(1);
    for (;;) {
        if (column >= 37) {
            ++row;
            column = 0;
            if (row >= 3) {
                ListNode<BoardPair>* node = self->pairs[Opponent].list.Begin();
                while (node != self->pairs[Opponent].list.End()) {
                    BoardPair* move = node->value;
                    node = node->next;
                    if (*move->first->changed || *move->second->changed) {
                        move->Reset();
                        --self->pairs[Opponent].list.count;
                    }
                }
                FinishSearch(self);
                return 1;
            }
        }
        edge = GetUnclaimedBoardEdge(gBoardGame, row, column);
        if (edge != NULL) {
            if (*edge->changed) {
                ++column;
                continue;
            }
            if (SimulateBoardEdgePlacement(gBoardGame, edge, Opponent ? !self->red : self->red) != 1) {
                *edge->marks[2] = 1;
                if (SearchBoardMovePairs(self, edge, Opponent ? !self->red : self->red)) {
                    for (ListNode<BoardMove>* node = self->pending.Begin();
                         node != self->pending.End(); node = node->next) {
                        BoardMove* source = node->value;
                        BoardPair* move = self->pairs[Opponent].pool.Allocate();
                        move->first = edge;
                        move->second = source->edge;
                        move->flags = source->flags;
                        move->captureScore = source->captureScore;
                        move->conversionScore = source->conversionScore;
                        self->pairs[Opponent].Append(move);
                    }
                    self->ResetPendingMoves();
                }
            }
            UndoSimulatedBoardMove(gBoardGame);
        }
        ++column;
        if (SearchTimedOut(start)) {
            break;
        }
    }
    self->progress[0] = row;
    self->progress[1] = column;
    return 0;
}

template s32 SearchPairs<true>(BoardSearch*, StateEvent*);
template s32 SearchPairs<false>(BoardSearch*, StateEvent*);

extern "C" s32 ScanOpponentBoardEdges(BoardSearch* self, StateEvent*) {
    u32 start = OSGetTick();
    s32 column, row;
    row = self->progress[0];
    column = self->progress[1];
    ClearBoardEdgeMarkLayer(1);
    Board* const& board = gBoardGame;
    for (;;) {
        if (column >= 37) {
            ++row;
            column = 0;
            if (row >= 3) {
                // The column counter has just wrapped to zero. Reuse it for the board scan.
                for (; column < 3; ++column) {
                    for (row = 0; row < 37; ++row) {
                        BoardEdge* edge = GetBoardEdge(gBoardGame, column, row);
                        if (edge != NULL && *edge->changed != 0) {
                            *edge->result = 2;
                        }
                    }
                }
                FinishSearch(self);
                return 1;
            }
        }
        BoardEdge* edge = GetBoardEdge(board, row, column);
        if (edge != NULL) {
            SearchSingleBoardMoves(self, edge, !self->red);
        }
        ++column;
        if (SearchTimedOut(start)) {
            break;
        }
    }
    self->progress[0] = row;
    self->progress[1] = column;
    return 0;
}
