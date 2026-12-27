#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/IdMapController.h"
#include "game/Memory.h"
#include "game/RoomActors.h"
#include "game/OrderList.h"
#include "game/Task.h"

#ifdef AWL_HOST
#include "game/ObjectBoxStorage.h"
#include "game/ResidentTask.h"
#else
struct ObjectBoxStorage;
#endif
struct ResidentDisplay;
struct ResidentManager;

struct ResidentMode {
    s32 mode;
    s32 variant;
    f32 time;
    s32 flags;
};

struct ResidentAction {
    u32 value;
};

extern "C" {
ResidentSave* FindSavedResident(void*, s32);
u32 GetGameTimeChapter(const GameTime*);
#ifdef AWL_HOST
static inline s32 TakeRandomBoxItem(ObjectBoxStorage* box) { return box->TakeRandom(); }
#else
s32 TakeRandomBoxItem(ObjectBoxStorage*);
#endif
void ClearAnimalPurchaseOrder(OrderList*);
void ClearBreedingOrder(OrderList*);
void ClearSupplyOrderSlot(OrderList*, s32);
void ClearToolOrders(OrderList*);
void ClearFacilityUpgradeOrders(OrderList*);
void ClearAnimalSaleOrder(OrderList*);
void SyncResidentScheduleToClock(Resident*);
ResidentSave* GetResidentSave(Resident*);
ResidentDisplay* GetActiveResidentDisplay(Resident*);
void ResetResidentLookAt(Resident*);
void ReleaseResidentMapKey(Resident*);
#ifdef AWL_HOST
void QueryResidentInteractionTarget(ResidentTask*, TargetId*);
s32 SetSavedResidentTaskType(ResidentSave*, s32);
#else
void QueryResidentInteractionTarget(void*, s32);
s32* ReplaceResidentTask(s32, void*, Resident*);
s8 SetSavedResidentTaskType(ResidentSave*, s32);
#endif
u8 SetResidentDailySchedule(ResidentSave*, u8);
bool TryReserveResidentRoute(RoomActors*, s32);
bool HasResidentRouteReservation(RoomActors*, s32);
void ReleaseResidentRouteReservation(RoomActors*, s32);
void DrawActorDisplay(ResidentDisplay*);
void SelectResidentModelVariant(ResidentManager*, s32, s32);
s32 GetSelectedResidentVariant(ResidentManager*, s32);
u32 AddResidentMapHistoryKey(IdHistory*, s32, u32);
void RegisterUpdateTask(UpdateQueue*, UpdateTask*, u32);
u32 GetPackedArrayValue(const PackedArray*, u32);
extern RoomActors* roomActorsAlias;
extern void* gSaveGame;
extern ResidentManager* gResidentManager;
extern GameClock* gClockAlias;
extern TaskManager* gTasksAlias;
void* memcpy(void*, const void*, size_t);

void TakeRandomRefrigeratorItemForSpouse(ObjectBoxStorage* box) {
    TakeRandomBoxItem(box);
}

void TakeRandomRefrigeratorItemForChild(ObjectBoxStorage* box) {
    TakeRandomBoxItem(box);
}

OrderList* AddFacilityUpgradeOrder(OrderList* orders, s32 upgrade) {
    orders->data.flags |= 1 << upgrade;
    return orders;
}

OrderList* RemoveFacilityUpgradeOrder(OrderList* orders, s32 upgrade) {
    orders->data.flags &= ~(1 << upgrade);
    return orders;
}

bool IsAnimalInBreedingOrder(const OrderList* orders, s8 slot) {
    if (slot == orders->data.service.slot || slot == orders->data.service.partner) {
        return true;
    }
    return false;
}

}

void OrderList::Clear() {
#ifdef AWL_HOST
    // The ledger transfers the whole record, including alignment gaps.
    __builtin_memset(&data, 0, sizeof(data));
#endif
    ClearAnimalPurchaseOrder(this);
    ClearBreedingOrder(this);
    for (s32 slot = 0; slot < 3; ++slot) {
        ClearSupplyOrderSlot(this, slot);
    }
    ClearToolOrders(this);
    ClearFacilityUpgradeOrders(this);
    ClearAnimalSaleOrder(this);
}

extern "C" {
OrderList* CopyOrderDetails(OrderList* orders, OrderList* source) {
    orders->data.sale.name = source->data.sale.name;
    orders->data.sale.field10 = source->data.sale.field10;
    orders->data.sale.kind = source->data.sale.kind;
    orders->data.sale.slot = source->data.sale.slot;
    orders->data.service.name = source->data.service.name;
    orders->data.service.kind = source->data.service.kind;
    orders->data.service.slot = source->data.service.slot;
    orders->data.service.partner = source->data.service.partner;
    orders->data.purchase = source->data.purchase;
    memcpy(orders->data.supplies, source->data.supplies, sizeof(orders->data.supplies));
    orders->data.tools = source->data.tools;
    orders->data.flags = source->data.flags;
    return orders;
}

void ReleaseBulkOrderStorage(BulkOrders* orders) {
    if (orders->purchases) {
        delete[] orders->purchases;
        orders->purchases = NULL;
    }
    if (orders->services) {
        delete[] orders->services;
        orders->services = NULL;
    }
    if (orders->sales) {
        delete[] orders->sales;
        orders->sales = NULL;
    }
    orders->purchaseCapacity = 0;
    orders->serviceCapacity = 0;
    orders->saleCapacity = 0;
    ResetBulkOrderCounts(orders);
}

u8* GetBulkPurchaseId(const BulkOrders* orders, u16 index) {
    if (index >= orders->purchaseCount) {
        return NULL;
    }
    return &orders->purchases[index];
}

Service* GetBulkAnimalOrder(const BulkOrders* orders, u16 index) {
    if (index >= orders->serviceCount) {
        return NULL;
    }
    return &orders->services[index];
}

Sale* GetBulkAnimalSale(const BulkOrders* orders, u16 index) {
    if (index >= orders->saleCount) {
        return NULL;
    }
    return &orders->sales[index];
}

s32 DrawResidentActor(Resident* resident) {
    ResidentDisplay* display = GetActiveResidentDisplay(resident);
    if (display) {
        DrawActorDisplay(display);
    }
    return 0;
}

#ifdef AWL_HOST
void QueryResidentActorTarget(Resident* resident, TargetId* query) {
    QueryResidentInteractionTarget(GetResidentTask(resident), query);
}

bool RegisterResidentLateUpdate(Resident* resident) {
    gTasks->UpdateQueue::Register(resident, 0x1018);
    return false;
}

void ChangeResidentActivity(Resident* resident, s32 kind) {
    ResidentTask* task = ReplaceResidentTask(kind, resident->taskStorage, resident);
    SetSavedResidentTaskType(GetResidentSave(resident), task->type);
}
#else
void QueryResidentActorTarget(Resident* resident, s32 query) {
    QueryResidentInteractionTarget(&Field<u8>(resident, 0x178), query);
}

bool RegisterResidentLateUpdate(Resident* resident) {
    void* task = resident;
    if (task) {
        task = &Field<UpdateTask>(resident, 0xA0);
    }
    RegisterUpdateTask(&static_cast<UpdateQueue&>(*gTasksAlias), static_cast<UpdateTask*>(task), 0x1018);
    return false;
}

void ChangeResidentActivity(Resident* resident, s32 kind) {
    const s32* task = ReplaceResidentTask(kind, &Field<u8>(resident, 0x178), resident);
    SetSavedResidentTaskType(GetResidentSave(resident), *task);
}
#endif

void SwitchResidentSchedule(Resident* resident, u8 schedule) {
    SetResidentDailySchedule(GetResidentSave(resident), schedule);
    SyncResidentScheduleToClock(resident);
}

u8 IsResidentInView(Resident* resident) {
#ifdef AWL_HOST
    return resident->flags.Get(0) != 0;
#else
    return GetPackedArrayValue(&Field<PackedArray>(resident, 0x15C), 0) != 0;
#endif
}

s32 GetResidentModelVariant(Resident* resident) {
    return GetSelectedResidentVariant(gResidentManager, resident->id);
}

void SetResidentModelVariant(Resident* resident, s32 variant) {
    ResidentManager* manager = gResidentManager;
    ResetResidentLookAt(resident);
    SelectResidentModelVariant(manager, resident->id, variant);
}

bool IsResidentMoodHigh(Resident* resident) {
#ifdef AWL_HOST
    return GetResidentSave(resident)->mood >= 70;
#else
    return Field<u8>(FindSavedResident(gSaveGame, resident->id), 7) >= 70;
#endif
}

bool IsResidentMoodLow(Resident* resident) {
#ifdef AWL_HOST
    return GetResidentSave(resident)->mood <= 30;
#else
    return Field<u8>(FindSavedResident(gSaveGame, resident->id), 7) <= 30;
#endif
}

bool IsChildPastFirstChapter(Resident* resident) {
    return resident->id == 1 && GetGameTimeChapter(gClockAlias) >= 1;
}

s32 GetPairedActionChoice(u32 actor) {
    switch (actor) {
    case 1:
        return 1;
    case 2:
        return 2;
    case 3:
        return 3;
    case 4:
        return 4;
    case 7:
        return 5;
    case 9:
        return 6;
    case 13:
        return 7;
    case 27:
        return 8;
    case 26:
        return 9;
    default:
        return 0;
    }
}

s32 GetResidentDialogueSlot(u32 actor) {
    switch (actor) {
    case 2:
        return 1;
    case 3:
        return 2;
    case 4:
        return 3;
    case 6:
        return 4;
    case 7:
        return 5;
    case 8:
        return 6;
    case 9:
        return 7;
    case 10:
        return 8;
    case 11:
        return 9;
    case 12:
        return 0xA;
    case 13:
        return 0xB;
    case 14:
        return 0xC;
    case 15:
        return 0xD;
    case 16:
        return 0xE;
    case 17:
        return 0xF;
    case 18:
        return 0x10;
    case 19:
        return 0x11;
    case 20:
        return 0x12;
    case 21:
        return 0x13;
    case 22:
        return 0x14;
    case 23:
        return 0x15;
    case 24:
        return 0x16;
    case 25:
        return 0x17;
    case 26:
        return 0x18;
    case 27:
        return 0x19;
    case 28:
        return 0x1A;
    case 29:
        return 0x1B;
    case 30:
        return 0x1C;
    case 31:
        return 0x1D;
    default:
        return 0;
    }
}

bool HasResidentRouteSearchLock(Resident* resident) {
    return HasResidentRouteReservation(roomActorsAlias, resident->id);
}

bool TryAcquireResidentRouteSearchLock(Resident* resident) {
    return TryReserveResidentRoute(roomActorsAlias, resident->id);
}

void ReleaseResidentRouteSearchLock(Resident* resident) {
    ReleaseResidentRouteReservation(roomActorsAlias, resident->id);
}

u32 ReserveResidentMapKey(Resident* resident, s32 map, u32 key) {
    ReleaseResidentMapKey(resident);
#ifdef AWL_HOST
    resident->history = AwlResidentMapHistory().Add(map, key);
    return resident->history;
#else
    u32 index = AddResidentMapHistoryKey(&Field<IdHistory>(roomActorsAlias, 0x100), map, key);
    Field<u32>(resident, 0x14C) = index;
    return index;
#endif
}

ResidentMode* AssignResidentMotionMode(ResidentMode* mode, ResidentMode* source) {
    mode->mode = source->mode;
    mode->variant = source->variant;
    mode->time = source->time;
    mode->flags = source->flags;
    return mode;
}

u8 HasResidentMotionData(const ResidentAction* action) {
    s32 flag = static_cast<s32>(action->value & 0x10000000) >> 28;
    return flag != 0;
}
}
