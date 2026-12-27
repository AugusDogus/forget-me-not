#include "disc.h"
#include "game/EventCommands.h"
#include "game/FieldActor.h"
#include "game/FrameEvents.h"
#include "game/LivestockRecord.h"
#include "game/Location.h"
#include "game/MapCondition.h"
#include "game/OrderManager.h"
#include "game/RoomActors.h"
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#include "game/StoredMapItem.h"
#include "sdk/aram.h"
#include "sdk/boot.h"
#include "sdk/dvd.h"
#include "sdk/grass.h"

#include <cassert>

void InitializeGame();

extern "C" {
void InitializeFirstChapterSave();
s32 UpdateScheduledFarmOrders(OrderManager*, u32);
void CheckScheduledFarmOrderEvents(void*);
s32 CheckFacilityPurchaseOrder(s32, const Money*, s32*, u8);
s32 GetEventProperty(s32, s32);
s32 GetSavedOrderNoticeAnimalId(void*, s32);
s32 GetFacilityPurchasePrice(s32);
u8 IsFacilityOwnedOrUnderConstruction(s32);
s32 CheckFacilityOrderAvailability(s32*);
bool StartFacilityUpgrade(UpgradeOrder*, s32);
bool TickFacilityUpgrade(UpgradeOrder*);
void FinishFacilityUpgrade(UpgradeOrder*);
StoredMapItem* CreateMapItemRecord(void*, s32, s32, const Vec&, const Vec&);
StoredDrop* CreateMapDropRecord(void*, s32, s32, const Vec&, s32);
StoredMapItem* GetMapItemRecord(MapItemDataManager*, u32);
StoredDrop* GetMapDropRecord(MapItemDataManager*, u32);
void RemoveMapItemsInRestrictedAreas(MapItemDataManager*);
s32 TickInteractionTask(InteractionTask*);
void CollectOrderBalance(s32);
void StageDeferredFarmOrders(OrderManager*);
void SettleChapterFarmOrders(OrderManager*);
void FulfillBreedingOrder(void*);
u32 GetCowPregnancyDays(const Livestock*);
}

namespace {
void checkProperties(SaveGame& save, RuntimeState& state, EventManager& manager, OrderManager& orders) {
    const auto property = [&](s32 id, s32 index = 0) {
        EventArgs args{};
        args.values[0].integer = id;
        args.values[1].integer = index;
        assert(DispatchEventCommand(&manager.script, 152, &args) == 0);
        assert(manager.script.depth == 1);
        manager.script.Drop();
        return manager.script.stack[1];
    };
    manager.state = 2;
    assert(&ActiveFarmOrder() == &save.activeStatement);
    orders.ids[2] = 0x4F6;
    assert(property(5, 2) == 0x4F6 && property(5, 0) == 0);
    auto& stock = save.activeStatement.stock.quantities;
    stock[Stock::Products - 1] = 2;
    assert(property(2) && !property(1) && property(13));
    stock.Clear();
    stock[Stock::Products + Stock::Crops - 1] = 1;
    assert(property(1) && !property(2) && property(13));
    auto& data = save.activeStatement.orders.data;
    data.purchase = 1;
    data.service.slot = 2;
    data.tools = 1;
    data.flags = 2;
    data.sale.slot = 3;
    assert(property(14) && property(15) && property(16) && property(17) && property(18));
    assert(!property(3) && property(4));
    data.supplies[1] = 3;
    assert(property(3));
    manager.state = 0;
    assert(&ActiveFarmOrder() == &state.statement);
    for (s32 id = 13; id <= 18; ++id) assert(!property(id));
    for (u32 flag : {0x37, 0x39}) {
        save.eventFlags.story.Set(flag);
        assert(&ActiveFarmOrder() == &save.activeStatement && property(13));
        save.eventFlags.story.Set(flag, false);
        assert(&ActiveFarmOrder() == &state.statement);
    }
    save.activeStatement.Clear();
    manager.state = 2;
}

void checkShipment(SaveGame& save, OrderManager& manager) {
    auto& schedule = save.orderSchedule;
    auto& flags = save.eventFlags.story;
    gClock->Set(0, 0, 0, 1, 8, 10, 0);
    save.rooms[7] = 10;
    SavedResident(&save, 7)->dailySchedule = 2;
    SetFarmOrderPickupWindow(&schedule, *gClock);
    SetAnimalSaleWindow(&schedule, *gClock);
    SetAnimalDeliveryTime(&schedule, *gClock);
    GameTime settlement(*gClock);
    settlement.AddMinutes(60);
    SetShipmentSettlementWindow(&schedule, settlement);
    assert(GetEventProperty(6, 0) == 8 && GetEventProperty(7, 0) == 41);
    assert(GetEventProperty(8, 0) == 9 && GetEventProperty(9, 0) == 10);

    auto& order = save.orderSelection.data;
    order.supplies[0] = 3;
    order.tools = 1;
    order.purchase = 25;
    const s32 product = ProductId(0);
    const s32 crop = CropId(0);
    assert(save.productStorage.Change(product, 3, -1));
    assert(save.cropStorage.Change(crop, 5, -1));
    assert(save.productStorage.Change(FirstSeed, 1, -1));
    const s32 income = (3 * itemTable[product].price + 5 * itemTable[crop].price) * 5;
    assert(income > 0);
    UpdateScheduledFarmOrders(&manager, 0);
    assert(schedule.reset && order.purchase == 25);
    UpdateScheduledFarmOrders(&manager, 4);
    assert(!schedule.reset && order.purchase == OrderList::NoKind);
    assert(save.statement.stock.quantities.Get(0) == 3);
    assert(save.statement.stock.quantities.Get(Stock::Products) == 5);
    assert(save.productStorage.Quantity(FirstSeed) == 1 && (save.animalOrders.data.flags & 0x20));
    assert(save.pendingOrder.kind == 25 && flags.Test(0x36));
    CheckScheduledFarmOrderEvents(&manager);
    assert(flags.Test(0x3A));
    gClock->AddMinutes(30);
    UpdateScheduledFarmOrders(&manager, 4);
    assert(!flags.Test(0x3A) && !schedule.enabled[1]);
    gClock->AddMinutes(30);
    CheckScheduledFarmOrderEvents(&manager);
    assert(flags.Test(0x3C));
    UpdateScheduledFarmOrders(&manager, 4);
    assert(!flags.Test(0x36) && flags.Test(0x37));
    assert(save.field11A4C.amount.value == income && (save.animalOrders.data.flags & 0x40));
    assert(save.ledger.days[1].income == income && GetEventProperty(0, 0) == income);
    assert(save.shelf.Quantity(AnimalSupplyId(0)) == 3);
    assert(manager.ids[0] == FarmToolId(0) && save.toolRack.HasItem(manager.ids[0]));
    assert(manager.flags[0] && manager.flags[1] && manager.flags[2]);
    assert(!save.statement.stock.HasProducts() && save.activeStatement.stock.HasProducts());
    gClock->AddMinutes(30);
    UpdateScheduledFarmOrders(&manager, 4);
    assert(!flags.Test(0x3C) && save.field11A4C.amount.value == income);
    const s32 balance = save.money.amount.value;
    CollectOrderBalance(0);
    CollectOrderBalance(0);
    assert(save.money.amount.value == balance + income && !save.field11A4C.amount.value);
    flags.Set(0x37, false);
}

void checkBreeding(SaveGame& save, OrderManager& manager) {
    auto& service = save.activeStatement.orders.data.service;
    service.slot = 49;
    service.partner = 50;
    save.eventFlags.story.Set(0x38);
    FulfillBreedingOrder(&manager);
    assert(save.eventFlags.story.Test(0x38));
    service.partner = -1;
    FulfillBreedingOrder(&manager);
    assert(!save.eventFlags.story.Test(0x38));
    auto* cow = static_cast<Livestock*>(FindAnimalRecord(&save.animals, 49));
    assert(cow && cow->orderedPregnancy && !cow->naturalPregnancy && cow->field1A8 == 0);
    assert(GetCowPregnancyDays(cow) == 0);
    gClock->AddDays(3);
    assert(GetCowPregnancyDays(cow) == 3);
    save.orderSelection.data.service.Copy(service);
    save.orderSelection.data.service.kind = 1;
    StageDeferredFarmOrders(&manager);
    assert((save.animalOrders.data.flags & 8) && GetSavedOrderNoticeAnimalId(&manager, 3) == 49);
    assert(save.orderSelection.data.service.slot == -1);
    const s32 refund = save.field11A30.amount.value;
    const s32 balance = save.money.amount.value;
    CollectOrderBalance(1);
    assert(refund > 0 && save.money.amount.value == balance + refund && !save.field11A30.amount.value);
}

void checkFacilities(SaveGame& save, OrderManager& manager) {
    s32 unavailable = -1;
    assert(CheckFacilityPurchaseOrder(3, &save.money, &unavailable, true) == 4 && unavailable == 3);
    save.eventFlags.completed.Set(0x131);
    save.money.amount.Set(0);
    assert(CheckFacilityPurchaseOrder(3, &save.money, &unavailable, false) == 3);
    save.money.amount.Set(GetFacilityPurchasePrice(3));
    assert(!CheckFacilityPurchaseOrder(3, &save.money, &unavailable, false));
    save.orderSelection.data.flags = 8;
    save.orderSelection.data.supplies[1] = 2;
    StageDeferredFarmOrders(&manager);
    assert(save.upgradeOrder.state == 3 && save.upgradeOrder.active && save.eventFlags.story.Test(0x46));
    assert(save.orderSelection.data.flags == 0 && save.orderSelection.data.supplies[1] == 2);
    assert(manager.orders.orders.data.flags == 8);
    const s32 product = ProductId(0);
    assert(save.productStorage.Change(product, 1, -1));
    const s32 balance = save.money.amount.value;
    SettleChapterFarmOrders(&manager);
    assert(save.money.amount.value == balance + 5 * itemTable[product].price);
    assert(save.shelf.Quantity(AnimalSupplyId(1)) == 2);
    assert(save.ledger.year == 1 && save.ledger.season == 0 && save.ledger.day == 0);
    assert(save.ledger.days[0].orders.data.flags == 8);
    FinishFacilityUpgrade(&save.upgradeOrder);
    assert(save.facility3 && save.upgradeOrder.state == 5 && !save.upgradeOrder.active);
}

void checkFacilityMap(SaveGame& save) {
    FieldManager field;
    Vec point{193.83f, 12.9f, 134.69f};
    const Vec facing{0.02f, 0.0f, -0.99f};
    InteractionTask pond(212, 422, &point, &facing, 3.29f, 3.14f);
    auto* items = &save.mapItems;
    assert(CreateMapItemRecord(items, 1075, 1, point, origin));
    assert(CreateMapDropRecord(items, 1076, 1, point, 0));
    assert(!IsFacilityOwnedOrUnderConstruction(2));
    assert(StartFacilityUpgrade(&save.upgradeOrder, 2));
    assert(IsFacilityOwnedOrUnderConstruction(2));
    assert(TickFacilityUpgrade(&save.upgradeOrder) && save.eventFlags.story.Test(3));
    assert(!LocationAvailable(132) && !TickInteractionTask(&pond) && pond.room == 0);
    RemoveMapItemsInRestrictedAreas(items);
    assert(GetMapItemRecord(items, 0) && GetMapDropRecord(items, 0));

    FinishFacilityUpgrade(&save.upgradeOrder);
    assert(IsFacilityOwnedOrUnderConstruction(2));
    assert(LocationAvailable(132) && !TickInteractionTask(&pond) && pond.room == 1);
    RemoveMapItemsInRestrictedAreas(items);
    assert(!GetMapItemRecord(items, 0) && !GetMapDropRecord(items, 0));

    for (s32 id : {0, 1}) {
        assert(StartFacilityUpgrade(&save.upgradeOrder, id));
        for (s32 day = 1; day < 5; ++day) assert(!TickFacilityUpgrade(&save.upgradeOrder));
        assert(TickFacilityUpgrade(&save.upgradeOrder));
        FinishFacilityUpgrade(&save.upgradeOrder);
        assert(EvaluateMapObjectCondition(id) && LocationAvailable(id == 0 ? 58 : 56));
    }
    assert(CheckFacilityOrderAvailability(nullptr) == 1);
    save.calfAreaActive = true;
    assert(LocationAvailable(77));
    for (const Vec& area : {Vec{162, 13, 136}, Vec{178, 13, 130}, Vec{179, 13, 148}, point}) {
        assert(CreateMapItemRecord(items, 1075, 1, area, origin));
    }
    assert(CreateMapItemRecord(items, 1075, 9, point, origin));
    RemoveMapItemsInRestrictedAreas(items);
    const auto* remaining = GetMapItemRecord(items, 0);
    assert(remaining && remaining->room == 9 && !GetMapItemRecord(items, 1));
}
} // namespace

int main(int argc, char** argv) {
    assert(argc == 2);
    const awl::Disc disc(argv[1]);
    awl::dvd::mount(disc);
    ARInit(nullptr, 0);
    ARQInit();
    InitializeGame();
    AwlCreateEraseManager("farm_orders", 1);
    RuntimeState state;
    SaveGame save;
    InitializeFirstChapterSave();
    EventManager events;
    OrderManager manager;
    events.script.shift = 0;
    checkProperties(save, state, events, manager);
    checkShipment(save, manager);
    checkBreeding(save, manager);
    checkFacilities(save, manager);
    checkFacilityMap(save);
}
