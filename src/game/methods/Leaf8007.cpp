#include "game/Field.h"
#include "game/ResidentRecord.h"
#ifdef AWL_HOST
#include "game/RoomActors.h"
#endif

extern "C" {

s32 UpdateResidentIdleMode() { return 0; }

s32 CheckResidentIdleModeChange() { return 0; }

s32 CheckResidentIdleModeInterrupt() { return 0; }

s32 HandleResidentIdleModeEvent() { return 3; }

s32 IsEmptyResidentActionFinished() { return 1; }

s32 CheckEmptyResidentActionChange() { return 0; }

s32 CheckInteractiveChildHoldChange() { return 0; }

s32 IsResidentWaypointWalkBusy() { return 1; }

s32 InterruptResidentTemporaryMotion() { return 1; }

s32 HandleResidentPriorityOverride() { return 1; }

s32 InterruptResidentPriorityOverride() { return 1; }

s32 HandleResidentReadyTransition() { return 0; }

s32 TestResidentReadyTransition() { return 1; }

s32 IsResidentTransitionReady() { return 1; }

s32 HandleResidentCompletionTransition() { return 0; }

s32 TestResidentCompletionTransition() { return 1; }

s32 HandleResidentIdleAction() { return 0; }

s32 HandleDefaultResidentActionEvent() { return 3; }

s32 IsDefaultResidentActionFinished() { return 0; }

s32 AdvanceDefaultResidentAction() { return 0; }

s32 TestDefaultResidentAction() { return 0; }

s32 IsDefaultResidentActionReady() { return 0; }

s32 IsDefaultResidentActionBusy() { return 0; }

s32 HandleDefaultResidentAction() { return 0; }

s32 InterruptDefaultResidentAction() { return 0; }

void ClearResidentTargetCandidates(void* self) { Field<u32>(self, 4) = 0; }

void ClearResidentLocationCandidates(void* self) { Field<u32>(self, 4) = 0; }

u8 GetResidentConversationCount(const ResidentRecord* self) { return self->talkCount; }

u8 SetResidentDailySchedule(ResidentRecord* self, u8 value) {
    self->dailySchedule = value;
    return self->dailySchedule;
}

u8 SetResidentScheduleStep(ResidentRecord* self, u8 value) {
    self->scheduleStep = value;
    return self->scheduleStep;
}

void MarkResidentIntroduced(ResidentRecord* self) { self->introduced = 1; }

void MarkResidentGreeted(ResidentRecord* self) { self->greeted = 1; }

void MarkResidentStatTopic(ResidentRecord* self) { self->statTopic = 1; }

void ClearResidentStatTopic(ResidentRecord* self) { self->statTopic = 0; }

u8 SetResidentActionSequence(ResidentRecord* self, u8 value) {
    self->actionSequence = value;
    return self->actionSequence;
}

u8 SetResidentActionSequenceStep(ResidentRecord* self, u8 value) {
    self->actionStep = value;
    return self->actionStep;
}

#ifdef AWL_HOST
bool IsChildActionCounterActive(const RoomActors* self) { return self->childActionTicks != 0; }

void SetChildInterestFlags(RoomActors* self, u32 value) { self->childInterestFlags = value; }

void ClearChildInterestFlags(RoomActors* self) { self->childInterestFlags = 0; }

u32 IsChildInterestType1Pending(const RoomActors* self) { return (self->childInterestFlags >> 1) & 1; }

u32 IsChildInterestType6Pending(const RoomActors* self) { return (self->childInterestFlags >> 2) & 1; }

u32 IsChildInterestType5Pending(const RoomActors* self) { return (self->childInterestFlags >> 3) & 1; }

u32 IsChildInterestType2Pending(const RoomActors* self) { return (self->childInterestFlags >> 4) & 1; }

u32 IsChildInterestType3Pending(const RoomActors* self) { return (self->childInterestFlags >> 5) & 1; }

void ResetResidentHeldItemSlot(ResidentHeldItem* self) {
    self->actor = -1;
    self->item = 0;
}
#else
bool IsChildActionCounterActive(const void* self) { return Field<u32>(self, 0x8C) != 0; }

void SetChildInterestFlags(void* self, u32 value) { Field<u32>(self, 0x88) = value; }

void ClearChildInterestFlags(void* self) { Field<u32>(self, 0x88) = 0; }

u32 IsChildInterestType1Pending(const void* self) { return (Field<u32>(self, 0x88) >> 1) & 1; }

u32 IsChildInterestType6Pending(const void* self) { return (Field<u32>(self, 0x88) >> 2) & 1; }

u32 IsChildInterestType5Pending(const void* self) { return (Field<u32>(self, 0x88) >> 3) & 1; }

u32 IsChildInterestType2Pending(const void* self) { return (Field<u32>(self, 0x88) >> 4) & 1; }

u32 IsChildInterestType3Pending(const void* self) { return (Field<u32>(self, 0x88) >> 5) & 1; }

void ResetResidentHeldItemSlot(void* self) {
    Field<u32>(self, 4) = -1;
    Field<u32>(self, 8) = 0;
}
#endif

void SetActorDisplayEyes(void* self, u32 value) { Field<u32>(self, 0x124) = value; }

void SetActorDisplayMouth(void* self, u32 value) { Field<u32>(self, 0x128) = value; }

void ReleaseCatModelStorageHook() {}

void ReleaseDogModelStorageHook() {}

} // extern "C"

u32 ResidentRecord::GetSavedProfileValue() const { return savedValue; }
