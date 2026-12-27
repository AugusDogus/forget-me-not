#include "game/Field.h"

extern "C" {

void SetEraseTargetCheck(void* self, u8 value) { Field<u8>(self, 0xC8) = value; }

void OnPlayerViewChange(void*) {}

void ResetEraseFade(void* self) { Field<u32>(self, 4) = -1; }

s32 TickStarTask() { return 0; }

s32 EndStarTaskUpdate() { return 0; }

s32 IsScheduleEventAvailable() { return 1; }

u32 GetPreviousScheduleEvent(const void* self) { return Field<u32>(self, 0x30); }

s32 GetFallbackScheduleRange() { return 0xD; }

void DisableRecordPlayback(void* self) { Field<u8>(Field<void*>(self, 0), 8) = 0; }

u32 GetResidentScheduleCount(const void* self) { return Field<u32>(Field<void*>(self, 4), 0); }

bool IsResidentScheduleEmpty(const void* self) { return Field<u32>(self, 4) == 0; }

u8 GetResidentVisitCount(const void* self) { return Field<u8>(Field<void*>(self, 4), 3); }

bool IsResidentVisitEmpty(const void* self) { return Field<u32>(self, 4) == 0; }

u32 GetResidentLocationCount(const void* self) { return Field<u32>(Field<void*>(self, 4), 0); }

s16 GetResidentHomeLocation(const void* self) { return Field<s16>(Field<void*>(self, 4), 0); }

s16 GetResidentHomeRoom(const void* self) { return Field<s16>(Field<void*>(self, 4), 2); }

bool IsResidentMotionScheduleEmpty(const void* self) { return Field<u32>(self, 4) == 0; }

u16 GetMotionRuleCondition(const void* self) { return Field<u16>(Field<void*>(self, 4), 2); }

s32 GetDefaultMotionMinDuration() { return 0; }

s32 GetDefaultMotionMaxDuration() { return 0; }

s32 GetDefaultMotionInterval() { return 0; }

s32 GetDefaultMotionActionId() { return -1; }

u8 GetResidentWakeHour(const void* self) { return Field<u8>(Field<void*>(self, 8), 0); }

u8 GetResidentMoodBaseline(const void* self) { return Field<u8>(Field<void*>(self, 8), 1); }

u8 GetTargetActionRuleCount(const void* self) { return Field<u8>(Field<void*>(self, 4), 0); }

bool IsTargetActionRuleEmpty(const void* self) { return Field<u32>(self, 4) == 0; }

bool IsTargetActionGroupEmpty(const void* self) { return Field<u32>(self, 4) == 0; }

bool IsTargetActionSetEmpty(const void* self) { return Field<u32>(self, 4) == 0; }

s32 SkipWindTaskDraw() { return 0; }

u8 GetResidentLocationType(const void* self) { return Field<u8>(Field<void*>(self, 4), 0x12); }

u8 GetResidentLocationCategory(const void* self) { return Field<u8>(Field<void*>(self, 4), 0x13); }

void ClearAnimalDistances(void* self) { Field<u32>(self, 4) = 0; }

s32 SkipTerrainManagerBeginUpdate() { return 0; }

s32 SkipTerrainManagerDraw() { return 0; }

void UnbindTerrainPalette(void* self) { Field<u32>(self, 0x70) = 0; }

s32 SkipTerrainPartTick() { return 0; }

s32 SkipTerrainPartEndUpdate() { return 0; }

s32 SkipTerrainManagerTick() { return 0; }

s32 SkipTerrainManagerEndUpdate() { return 0; }

} // extern "C"
