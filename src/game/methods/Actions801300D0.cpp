#include "game/FarmOrders.h"
#include "game/Field.h"
#include "game/RoomActors.h"
#include "game/VectorMath.h"
#ifdef AWL_HOST
#include "game/SaveGame.h"
#endif

struct PackedArray;
struct Camera;
struct DayTimer;
struct PendingOrders;
struct AnimalData;

#ifdef AWL_HOST
typedef Money OrderBalance;
#else
struct OrderBalance {
    s32 field00;
    s32 money;
};
#endif

extern "C" {
ResidentSave* FindSavedResident(void*, s32);
s32 GetFacilityPurchasePrice(s32);
s32 CheckFacilityOrderAvailability(s32*);
void QueueFacilityUpgradeEvent(UpgradeOrder*);
s32 StagePendingAnimalOrders(PendingOrder*);
void TryQueueFarmOrderPickup(PendingOrder*);
void TryQueueAnimalOrderEvent(PendingOrder*);
void TryQueueShipmentSettlement(PendingOrder*);
Vec* GetCameraPosition(Camera*);
u32 GetPackedArrayValue(const PackedArray*, u32);
#ifndef AWL_HOST
extern void* gSaveGame;
#endif
extern Camera* gCameraAlias;

Vec* GetHorizontalCameraPosition(DayTimer*, Vec* out) {
    Vec* position = GetCameraPosition(gCameraAlias);
    CopyVector(out, position);
    out->y = 0.0f;
    return position;
}

bool IsLivestockOrderKind(s32 kind) {
    return kind < 25;
}

bool IsPoultryOrderKind(s32 kind) {
    return kind >= 25 && kind <= 29;
}

bool IsCattleOrderKind(s32 kind) {
    return kind >= 0 && kind <= 23;
}

s32 CheckFacilityPurchaseOrder(s32 facility, const OrderBalance* balance, s32* unavailable,
                               u8 ignorePrice) {
#ifndef AWL_HOST
    void* save = gSaveGame;
#endif
    s32 result = CheckFacilityOrderAvailability(unavailable);
    if (result == 0) {
#ifdef AWL_HOST
        if (!ignorePrice && GetFacilityPurchasePrice(facility) > balance->amount.value) {
#else
        if (!ignorePrice && GetFacilityPurchasePrice(facility) > balance->money) {
#endif
            result = 3;
            *unavailable = facility;
        }
#ifdef AWL_HOST
        if (facility == 3 && !gSaveGame->eventFlags.completed.Test(0x131)) {
#else
        if (facility == 3 && !GetPackedArrayValue(&Field<PackedArray>(save, 0x120A4), 0x131)) {
#endif
            result = 4;
            *unavailable = facility;
        }
    }
    return result;
}

void QueuePendingFacilityUpgrade(UpgradeOrder* order) {
    QueueFacilityUpgradeEvent(order);
}

AnimalOrders* SetOrderNoticeFlag(AnimalOrders* self, s32 index) {
    self->data.flags |= 1u << index;
    return self;
}

void ClearAnimalOrderNotices(AnimalOrders* self, s32 animalId) {
    if (self->data.id == animalId) {
        self->data.flags &= ~1u;
        self->data.flags &= ~2u;
    }
    if (self->data.first == animalId || self->data.second == animalId) {
        self->data.flags &= ~4u;
        self->data.flags &= ~8u;
    }
}

s32 PollAnimalOrderEvent(PendingOrder* self) {
    if (!self->state) {
        TryQueueAnimalOrderEvent(self);
        return 1;
    }
    return 0;
}

s32 CheckFarmOrderEventWindows(PendingOrder* self) {
    TryQueueFarmOrderPickup(self);
    TryQueueShipmentSettlement(self);
    return 1;
}

u8 MatchesDeliverySchedule(PendingOrder*, s32 schedule) {
#ifdef AWL_HOST
    return schedule == SavedResident(gSaveGame, 7)->dailySchedule;
#else
    return schedule == Field<u8>(FindSavedResident(gSaveGame, 7), 0x24);
#endif
}

void SetAnimalSaleWindow(OrderSchedule* self, GameTime& start) {
    self->saleStart.ticks = start.ticks;
    self->saleEnd.ticks = self->saleStart.ticks;
    self->saleEnd.AddMinutes(30);
    self->enabled[0] = true;
    self->enabled[1] = true;
}

void SetAnimalDeliveryTime(OrderSchedule* self, const GameTime& time) {
    self->delivery.ticks = time.ticks;
    self->enabled[2] = true;
}

void SetShipmentSettlementWindow(OrderSchedule* self, GameTime& start) {
    self->settlementStart.ticks = start.ticks;
    self->settlementEnd.ticks = self->settlementStart.ticks;
    self->settlementEnd.AddMinutes(30);
    self->enabled[3] = true;
    self->enabled[4] = true;
}

void SetFarmOrderPickupWindow(OrderSchedule* self, GameTime& start) {
    self->pickupStart.ticks = start.ticks;
    self->pickupEnd.ticks = self->pickupStart.ticks;
    self->pickupEnd.AddMinutes(30);
    self->reset = true;
    self->enabled[5] = true;
    self->enabled[6] = true;
}

s32 StageScheduledAnimalOrders(PendingOrders*) {
#ifdef AWL_HOST
    StagePendingAnimalOrders(&gSaveGame->pendingOrder);
#else
    StagePendingAnimalOrders(&Field<PendingOrder>(gSaveGame, 0x11B58));
#endif
    return 1;
}

s32 GetSavedOrderNoticeAnimalId(AnimalData*, s32 index) {
#ifdef AWL_HOST
    return GetOrderNoticeAnimalId(&gSaveGame->animalOrders, index);
#else
    return GetOrderNoticeAnimalId(&Field<AnimalOrders>(gSaveGame, 0x11A9C), index);
#endif
}
}

#include "game/Task.h"

struct LeafEffect : Task {
    virtual s32 BeginUpdate(u32);
    virtual s32 Draw(u32);
    virtual s32 LateUpdate(u32);
};

extern "C" {
void TrySpawnRandomLeaf(LeafEffect*);
void UpdateLeafParticles(LeafEffect*);
void DrawActiveLeafParticles(LeafEffect*);
#ifdef AWL_HOST
u32* AwlLeafSpawnTimer(LeafEffect*);
#endif
void RegisterDrawTask(DrawQueue&, DrawTask*, u32);
void RegisterUpdateTask(UpdateQueue&, UpdateTask*, u32);
extern TaskManager* gTasksAlias;

s32 QueueLeafEffectUpdate(LeafEffect* self, u32) {
    UpdateTask* task = self;
    RegisterUpdateTask(*gTasksAlias, task, 0x1000);
    return 0;
}

s32 UpdateLeafEffect(LeafEffect* self, u32) {
#ifdef AWL_HOST
    u32& spawnTimer = *AwlLeafSpawnTimer(self);
#else
    u32& spawnTimer = Field<u32>(self, 0xBC);
#endif
    ++spawnTimer;
    if (spawnTimer >= 30) {
        spawnTimer = 0;
        TrySpawnRandomLeaf(self);
    }
    UpdateLeafParticles(self);
    DrawTask* task = self;
    RegisterDrawTask(*gTasksAlias, task, 0x2001);
    return 0;
}

s32 DrawLeafEffect(LeafEffect* self, u32) {
    DrawActiveLeafParticles(self);
    return 0;
}
}
