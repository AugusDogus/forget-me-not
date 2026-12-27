#include "game/Field.h"
#include "game/OrderList.h"

extern "C" {

extern void* roomActorsAlias;

void ClearAnimalPurchaseOrder(OrderList* self) { self->data.purchase = OrderList::NoKind; }

void ClearToolOrders(OrderList* self) { self->data.tools = 0; }

void ClearFacilityUpgradeOrders(OrderList* self) { self->data.flags = 0; }

s32 CheckResidentInterruptOverride() { return 0; }

void SetResidentMotionState(void* self, u32 value) { Field<u32>(self, 0x130) = value; }

u32 GetInteractiveChildHoldTicks() { return Field<u32>(roomActorsAlias, 0x90); }

u32 GetHeldChildStickUpCount() { return Field<u32>(roomActorsAlias, 0x94); }

u32 GetHeldChildYButtonCount() { return Field<u32>(roomActorsAlias, 0x98); }

u32 GetHeldChildXButtonCount() { return Field<u32>(roomActorsAlias, 0x9C); }

u32 GetChildCarryTicks() { return Field<u32>(roomActorsAlias, 0xA0); }

u8* GetResidentTask(u8* self) { return self + 0x178; }

u8* GetResidentBehavior(u8* self) { return self + 0x198; }

u8* GetResidentMainAction(u8* self) { return self + 0x1B8; }

u8* GetResidentPriorityAction(u8* self) { return self + 0x2B8; }

u8* GetResidentSecondaryAction(u8* self) { return self + 0x2D8; }

u8* GetResidentActivity(u8* self) { return self + 0x178; }

u8* GetResidentBehaviorType(u8* self) { return self + 0x198; }

u8* GetResidentMainActionType(u8* self) { return self + 0x1B8; }

u8* GetResidentMapHistory() { return static_cast<u8*>(roomActorsAlias) + 0x100; }

void InitResidentMotionFlags(void* self, u32 value) { Field<u32>(self, 0) = value; }

void CopyResidentMotionFlags(void* self, const void* other) {
    Field<u32>(self, 0) = Field<u32>(other, 0);
}

void DefaultResidentActionUpdate() {}

void ClearNearbyLocationScores(void* self) { Field<u32>(self, 4) = 0; }

void ClearResidentLocationScores(void* self) { Field<u32>(self, 4) = 0; }

} // extern "C"
