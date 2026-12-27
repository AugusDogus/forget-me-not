#include "game/Field.h"
#include "game/OrderList.h"
#ifdef AWL_HOST
#include "game/ResidentAction.h"
#include "game/ResidentTask.h"

struct LocationScoreList {
    virtual ~LocationScoreList();
    u32 count;
};
#endif

extern "C" {

extern void* roomActorsAlias;

void ClearAnimalPurchaseOrder(OrderList* self) { self->data.purchase = OrderList::NoKind; }

void ClearToolOrders(OrderList* self) { self->data.tools = 0; }

void ClearFacilityUpgradeOrders(OrderList* self) { self->data.flags = 0; }

s32 CheckResidentInterruptOverride() { return 0; }

#ifdef AWL_HOST
void SetResidentMotionState(Resident* self, s32 value) { self->state = value; }
#else
void SetResidentMotionState(void* self, u32 value) { Field<u32>(self, 0x130) = value; }
#endif

#ifdef AWL_HOST
u32 GetInteractiveChildHoldTicks() { return roomActors->childHoldTicks; }

u32 GetHeldChildStickUpCount() { return roomActors->stickUpCount; }

u32 GetHeldChildYButtonCount() { return roomActors->yButtonCount; }

u32 GetHeldChildXButtonCount() { return roomActors->xButtonCount; }

u32 GetChildCarryTicks() { return roomActors->childCarryTicks; }
#else
u32 GetInteractiveChildHoldTicks() { return Field<u32>(roomActorsAlias, 0x90); }

u32 GetHeldChildStickUpCount() { return Field<u32>(roomActorsAlias, 0x94); }

u32 GetHeldChildYButtonCount() { return Field<u32>(roomActorsAlias, 0x98); }

u32 GetHeldChildXButtonCount() { return Field<u32>(roomActorsAlias, 0x9C); }

u32 GetChildCarryTicks() { return Field<u32>(roomActorsAlias, 0xA0); }
#endif

#ifdef AWL_HOST
ResidentTask* GetResidentTask(Resident* self) {
    return reinterpret_cast<ResidentTask*>(self->taskStorage);
}

ResidentAction* GetResidentMainAction(Resident* self) {
    return reinterpret_cast<ResidentAction*>(self->mainStorage);
}

ResidentAction* GetResidentPriorityAction(Resident* self) {
    return reinterpret_cast<ResidentAction*>(self->priorityStorage);
}

ResidentAction* GetResidentSecondaryAction(Resident* self) {
    return reinterpret_cast<ResidentAction*>(self->secondaryStorage);
}

const s32* GetResidentActivity(Resident* self) { return &GetResidentTask(self)->type; }
const s32* GetResidentMainActionType(Resident* self) { return &GetResidentMainAction(self)->type; }
#else
u8* GetResidentTask(u8* self) { return self + 0x178; }

u8* GetResidentBehavior(u8* self) { return self + 0x198; }

u8* GetResidentMainAction(u8* self) { return self + 0x1B8; }

u8* GetResidentPriorityAction(u8* self) { return self + 0x2B8; }

u8* GetResidentSecondaryAction(u8* self) { return self + 0x2D8; }

u8* GetResidentActivity(u8* self) { return self + 0x178; }

u8* GetResidentBehaviorType(u8* self) { return self + 0x198; }

u8* GetResidentMainActionType(u8* self) { return self + 0x1B8; }
#endif

#ifdef AWL_HOST
IdHistory* GetResidentMapHistory(const Resident*) { return &AwlResidentMapHistory(); }
#else
u8* GetResidentMapHistory() { return static_cast<u8*>(roomActorsAlias) + 0x100; }
#endif

void InitResidentMotionFlags(void* self, u32 value) { Field<u32>(self, 0) = value; }

void CopyResidentMotionFlags(void* self, const void* other) {
    Field<u32>(self, 0) = Field<u32>(other, 0);
}

void DefaultResidentActionUpdate() {}

#ifdef AWL_HOST
void ClearNearbyLocationScores(LocationScoreList* self) { self->count = 0; }

void ClearResidentLocationScores(LocationScoreList* self) { self->count = 0; }
#else
void ClearNearbyLocationScores(void* self) { Field<u32>(self, 4) = 0; }

void ClearResidentLocationScores(void* self) { Field<u32>(self, 4) = 0; }
#endif

} // extern "C"
