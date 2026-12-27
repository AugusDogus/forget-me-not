#include "game/Field.h"

extern "C" {
s32 ClearBoardEdgeMarkLayer(s32);
void MeasureBoardBranchDepth(void*, void*, bool);

s32 MeasureBoardChainLength(void* self, void* node, bool mode) {
    ClearBoardEdgeMarkLayer(1);
    Field<s32>(self, 0x90) = 0;
    Field<s32>(self, 0x94) = 0;
    *Field<bool*>(node, 0x1C) = true;
    MeasureBoardBranchDepth(self, Field<void*>(node, 8), mode);
    s32 count = Field<s32>(self, 0x90);
    Field<s32>(self, 0x90) = 0;
    Field<s32>(self, 0x94) = 0;
    MeasureBoardBranchDepth(self, Field<void*>(node, 0xC), mode);
    count += Field<s32>(self, 0x90);
    return count + 1;
}
}
