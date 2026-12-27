#include "wlp0/BoardSearch.h"

extern "C" {
void MeasureBoardBranchDepth(BoardSearchState*, BoardVertex*, bool);

s32 MeasureBoardChainLength(BoardSearchState* self, BoardEdge* node, bool mode) {
    ClearBoardEdgeMarkLayer(1);
    self->longest = 0;
    self->depth = 0;
    *node->marks[1] = 1;
    MeasureBoardBranchDepth(self, node->first, mode);
    s32 count = self->longest;
    self->longest = 0;
    self->depth = 0;
    MeasureBoardBranchDepth(self, node->second, mode);
    count += self->longest;
    return count + 1;
}
}
