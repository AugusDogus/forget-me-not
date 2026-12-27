#include "dolphin/types.h"

extern "C" {
extern u8 boardEdgeMarkLayers[4][3][37];
void* memset(void*, int, u32);

void ClearBoardEdgeMarkLayer(s32 layer) {
    memset(boardEdgeMarkLayers[layer], 0, sizeof(boardEdgeMarkLayers[layer]));
}

void FillBoardEdgeMarkLayer(s32 mark, s32 layer) {
    memset(boardEdgeMarkLayers[layer], mark, sizeof(boardEdgeMarkLayers[layer]));
}
}
