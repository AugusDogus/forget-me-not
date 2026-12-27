#include "dolphin/types.h"
#include "game/Field.h"
#include "game/RecordPlayerSelection.h"
#include "game/ScheduleController.h"

extern "C" {
s32 ComputeChildOptionTextId(const ScheduleChoice* choice, u32 chapter) {
    return 0xBE + choice->skill * 3 + choice->variant + scheduleStages[chapter] * 21;
}

s32 ComputeChildChoiceMessageId(const ScheduleChoice* choice, u32 chapter) {
    return 0xE4 + choice->skill * 3 + choice->variant + scheduleStages[chapter] * 21;
}
}

RecordPlayerSelection::RecordPlayerSelection() : recordIndex(10), enabled(true) {}

struct RecordSet {
    u32 prefix;
    u8* entries;
};

struct RecordGroup {
    RecordSet records;
};

extern "C" {
void* InitResidentMotionRule(void*, s32, RecordSet*);

void* GetResidentMotionRule(void* self, const void* source, s32 index) {
    RecordGroup* group = Field<RecordGroup*>(source, 4);
    RecordSet* records = group ? &group->records : NULL;
    return InitResidentMotionRule(self, index, records);
}
}
