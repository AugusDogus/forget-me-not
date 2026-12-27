#include "game/Field.h"

extern "C" {
void ClearPathNodeOffsetBlocks(void*);
void ClearPathRecordBlocks(void*);

void ClearRouteSearchQueues(u8* self) {
    Field<s32>(self, 0x14) = 0;
    Field<s32>(self, 0x18) = 0;
    ClearPathNodeOffsetBlocks(self + 0x24);
    ClearPathRecordBlocks(self + 0x38);
    ClearPathRecordBlocks(self + 0x4C);
    ClearPathRecordBlocks(self + 0x60);
    ClearPathNodeOffsetBlocks(self + 0x74);
    Field<s32>(self, 0x1C) = 0;
    Field<s32>(self, 0x20) = 0;
}
}
