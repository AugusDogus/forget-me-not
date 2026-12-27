#include "game/Field.h"
#include "game/PathBlocks.h"

extern "C" {
extern s32 lbl_802A96D4[];

PathBlocks<PathRecord>* InitPathRecordBlocks(PathBlocks<PathRecord>* records) {
    Field<s32*>(records, 0) = lbl_802A96D4;
    records->offset = 0;
    records->count = 0;
    records->blocks = 0;
    records->first = NULL;
    return records;
}
}
