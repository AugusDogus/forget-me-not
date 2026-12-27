#include "game/Field.h"
#include "wlp0/BoardSearch.h"

#ifdef AWL_HOST
#include "game/List.inl"

BoardMove::BoardMove() : ListNode<BoardMove>(this) {}
BoardMove::~BoardMove() {}
BoardPair::BoardPair() : ListNode<BoardPair>(this) {}
BoardPair::~BoardPair() {}
#else
template <class T> static inline void InitBoardSearchNode(T* entry) {
    ListNode<T>* node = entry;
    node->prev = NULL;
    node->next = NULL;
    node->owner = NULL;
    node->value = entry;
}

extern "C" {
extern const u32 lbl_1_data_974[];
extern const u32 lbl_1_data_980[];
extern const u32 lbl_1_data_98C[];
extern const u32 lbl_1_data_9B0[];

BoardMove* ConstructBoardMove(BoardMove* move) {
    Field<const u32*>(move, 0x10) = lbl_1_data_9B0;
    InitBoardSearchNode(move);
    Field<const u32*>(move, 0x10) = lbl_1_data_974;
    return move;
}

BoardPair* ConstructBoardPair(BoardPair* pair) {
    Field<const u32*>(pair, 0x10) = lbl_1_data_98C;
    InitBoardSearchNode(pair);
    Field<const u32*>(pair, 0x10) = lbl_1_data_980;
    return pair;
}
}
#endif
