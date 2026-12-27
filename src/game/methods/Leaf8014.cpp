#include "game/Field.h"
#ifdef AWL_HOST
#include "game/RecordPlayer.h"
#include "game/EraseManager.h"
#include "game/ResidentTraits.h"

struct DefaultRoom {
    virtual ~DefaultRoom();
    const ResidentLocationData::Home* home;
};

struct LocationList {
    virtual ~LocationList();
    const ResidentLocationData::List* data;
};

struct LocationInfo {
    virtual ~LocationInfo();
    const ResidentLocationData::Record* data;
};
#endif

extern "C" {

#ifdef AWL_HOST
void SetEraseTargetCheck(EraseManager* self, bool value) { self->checkTarget = value; }
#else
void SetEraseTargetCheck(void* self, u8 value) { Field<u8>(self, 0xC8) = value; }
#endif

void OnPlayerViewChange(void*) {}

void ResetEraseFade(void* self) { Field<u32>(self, 4) = -1; }

s32 TickStarTask() { return 0; }

s32 EndStarTaskUpdate() { return 0; }

s32 IsScheduleEventAvailable() { return 1; }

u32 GetPreviousScheduleEvent(const void* self) { return Field<u32>(self, 0x30); }

s32 GetFallbackScheduleRange() { return 0xD; }

#ifdef AWL_HOST
void DisableRecordPlayback(RecordPlayer* self) { self->selection->enabled = false; }
#else
void DisableRecordPlayback(void* self) { Field<u8>(Field<void*>(self, 0), 8) = 0; }
#endif

#ifdef AWL_HOST
u32 GetResidentScheduleCount(const ScheduleList* self) { return self->schedule->count; }

bool IsResidentScheduleEmpty(const ResidentSchedule* self) { return self->day == NULL; }

u32 GetResidentVisitCount(const ResidentSchedule* self) { return self->day->count; }

bool IsResidentVisitEmpty(const ScheduleEntry* self) { return self->visit == NULL; }

u32 GetResidentLocationCount(const LocationList* self) { return self->data->count; }

s32 GetResidentHomeLocation(const DefaultRoom* self) { return self->home->location; }

s32 GetResidentHomeRoom(const DefaultRoom* self) { return self->home->room; }
#else
u32 GetResidentScheduleCount(const void* self) { return Field<u32>(Field<void*>(self, 4), 0); }

bool IsResidentScheduleEmpty(const void* self) { return Field<u32>(self, 4) == 0; }

u8 GetResidentVisitCount(const void* self) { return Field<u8>(Field<void*>(self, 4), 3); }

bool IsResidentVisitEmpty(const void* self) { return Field<u32>(self, 4) == 0; }

u32 GetResidentLocationCount(const void* self) { return Field<u32>(Field<void*>(self, 4), 0); }

s16 GetResidentHomeLocation(const void* self) { return Field<s16>(Field<void*>(self, 4), 0); }

s16 GetResidentHomeRoom(const void* self) { return Field<s16>(Field<void*>(self, 4), 2); }
#endif

bool IsResidentMotionScheduleEmpty(const void* self) { return Field<u32>(self, 4) == 0; }

u16 GetMotionRuleCondition(const void* self) { return Field<u16>(Field<void*>(self, 4), 2); }

s32 GetDefaultMotionMinDuration() { return 0; }

s32 GetDefaultMotionMaxDuration() { return 0; }

s32 GetDefaultMotionInterval() { return 0; }

s32 GetDefaultMotionActionId() { return -1; }

#ifdef AWL_HOST
u32 GetResidentWakeHour(const ResidentTraits* self) { return self->data->wakeHour; }

s32 GetResidentMoodBaseline(const ResidentTraits* self) { return self->data->baseline; }
#else
u8 GetResidentWakeHour(const void* self) { return Field<u8>(Field<void*>(self, 8), 0); }

u8 GetResidentMoodBaseline(const void* self) { return Field<u8>(Field<void*>(self, 8), 1); }
#endif

u8 GetTargetActionRuleCount(const void* self) { return Field<u8>(Field<void*>(self, 4), 0); }

bool IsTargetActionRuleEmpty(const void* self) { return Field<u32>(self, 4) == 0; }

bool IsTargetActionGroupEmpty(const void* self) { return Field<u32>(self, 4) == 0; }

bool IsTargetActionSetEmpty(const void* self) { return Field<u32>(self, 4) == 0; }

s32 SkipWindTaskDraw() { return 0; }

#ifdef AWL_HOST
s32 GetResidentLocationType(const LocationInfo* self) { return self->data->type; }

s32 GetResidentLocationCategory(const LocationInfo* self) { return self->data->category; }
#else
u8 GetResidentLocationType(const void* self) { return Field<u8>(Field<void*>(self, 4), 0x12); }

u8 GetResidentLocationCategory(const void* self) { return Field<u8>(Field<void*>(self, 4), 0x13); }
#endif

void ClearAnimalDistances(void* self) { Field<u32>(self, 4) = 0; }

s32 SkipTerrainManagerBeginUpdate() { return 0; }

s32 SkipTerrainManagerDraw() { return 0; }

void UnbindTerrainPalette(void* self) { Field<u32>(self, 0x70) = 0; }

s32 SkipTerrainPartTick() { return 0; }

s32 SkipTerrainPartEndUpdate() { return 0; }

s32 SkipTerrainManagerTick() { return 0; }

s32 SkipTerrainManagerEndUpdate() { return 0; }

} // extern "C"
