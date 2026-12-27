#include "game/Field.h"
#include "game/PathBlocks.h"
#ifdef AWL_HOST
#include <new>
#endif

extern "C" {
extern s32 lbl_802A96D4[];

PathBlocks<PathRecord>* InitPathRecordBlocks(PathBlocks<PathRecord>* records) {
#ifdef AWL_HOST
    return new (records) PathBlocks<PathRecord>;
#else
    Field<s32*>(records, 0) = lbl_802A96D4;
    records->offset = 0;
    records->count = 0;
    records->blocks = 0;
    records->first = NULL;
    return records;
#endif
}
}
