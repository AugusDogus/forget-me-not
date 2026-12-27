#include "dolphin/types.h"

struct BoardNode {
    u32* flags;
    u8 unknown[4];
    BoardNode* left;
    BoardNode* right;
    u8 data[0x48];
};

extern "C" {
extern BoardNode boardEdges[3][37];

BoardNode* GetBoardEdge(void*, s32 board, s32 index) {
    if (!boardEdges[board][index].left || !boardEdges[board][index].right) {
        return NULL;
    }
    return &boardEdges[board][index];
}

BoardNode* GetUnclaimedBoardEdge(void*, s32 board, s32 index) {
    if (!boardEdges[board][index].left || !boardEdges[board][index].right ||
        *boardEdges[board][index].flags != 0) {
        return NULL;
    }
    return &boardEdges[board][index];
}
}
