#include <cassert>
#include <cstring>

#include "game/Affection.h"
#include "game/AnimalCare.h"
#include "game/BroadcastSchedule.h"
#include "game/FarmOrders.h"
#include "game/FrameEvents.h"
#include "game/LivestockQueue.h"
#include "game/ProductQueue.h"
#include "game/ReportRecord.h"
#include "save_stream.h"

GameClock* gClock;
struct MapMotion* gMapMotion;
extern "C" {
s16 GetCurrentBroadcastProgram(const BroadcastSchedule*);
extern const u8 lbl_8034B620[4] = {10, 18, 0, 0};
extern const u8 lbl_8034B624[5] = {20, 40, 60, 80, 90};
s16 lbl_80346EC8 = 0, lbl_80346ECA = 2;
s16 lbl_80346ECC = 0, lbl_80346ECE = 23;
}

static void checkProducts() {
    ProductQueue queue;
    assert(PeekLivestockProduct(&queue) == 0);
    assert(DequeueLivestockProduct(&queue) == 0);
    for (int item = 1; item <= 82; ++item) {
        assert(EnqueueLivestockProduct(&queue, item) == (item < ProductQueue::Capacity));
    }
    assert(PeekLivestockProduct(&queue) == 44);
    SaveBuffer<162> stream;
    queue.Serialize(&stream);
    assert(stream.calls == 3 && stream.cursor == sizeof(stream.bytes));
    assert(stream.bytes[160] == 3 && stream.bytes[161] == 2);

    ProductQueue restored;
    stream.Rewind();
    restored.Serialize(&stream);
    for (int item = 44; item <= 82; ++item) {
        assert(PeekLivestockProduct(&restored) == item);
        assert(DequeueLivestockProduct(&restored) == item);
    }
    assert(DequeueLivestockProduct(&restored) == 0);
    queue.Clear();
    assert(queue.head == 0 && queue.tail == 0);
    for (s32 value : queue.values) assert(value == 0);
}

static void checkLivestockQueue() {
    LivestockQueue queue;
    for (s32 entry : queue.entries) assert(entry == -1);
    assert(queue.timer.ticks == 0xffffffff);
    queue.Enqueue(49, LivestockQueue::Outside);
    queue.Enqueue(50, LivestockQueue::Outside);
    queue.Enqueue(51, LivestockQueue::Barn);
    queue.Enqueue(52, LivestockQueue::Barn);
    queue.Enqueue(53, LivestockQueue::Barn);
    assert(queue.entries[3] == 49 && queue.entries[2] == 50);
    assert(queue.entries[7] == 51 && queue.entries[6] == 52 && queue.entries[5] == 53);
    queue.entries[LivestockQueue::Station] = 54;
    gClock->ticks = 12345;
    queue.Arrive(54);
    assert(queue.timer.ticks == 12345 + 5 * 600);

    SaveBuffer<76> stream;
    queue.Transfer(&stream);
    assert(stream.calls == 11 && stream.cursor == sizeof(stream.bytes));
    const u8 entranceSlots[] = {255, 255, 50, 255, 53, 52};
    assert(std::memcmp(stream.bytes + 64, entranceSlots, sizeof(entranceSlots)) == 0);
    LivestockQueue restored;
    stream.Rewind();
    restored.Transfer(&stream);
    assert(stream.calls == 11 && stream.cursor == sizeof(stream.bytes));
    for (int i = 0; i < 14; ++i) assert(restored.entries[i] == queue.entries[i]);
    for (int i = 0; i < 8; ++i) {
        assert(restored.arrived[i] == 1);
        assert(restored.returnRooms[i] == queue.returnRooms[i]);
    }
    assert(restored.timer.ticks == queue.timer.ticks);
}

static void checkOrders() {
    UpgradeOrder upgrade;
    assert(upgrade.state == 5 && upgrade.count == 0);
    upgrade.active = true;
    upgrade.count = 7;
    SaveBuffer<7> upgrades;
    upgrade.Serialize(&upgrades);
    assert(upgrades.cursor == 7 && upgrades.calls == 3 && upgrades.bytes[6] == 1);
    UpgradeOrder restoredUpgrade;
    upgrades.Rewind();
    restoredUpgrade.Serialize(&upgrades);
    assert(restoredUpgrade.active && restoredUpgrade.count == 7 && restoredUpgrade.state == 5);

    PendingOrder pending;
    assert(pending.kind == 0x1f && pending.details.otherKind == 0x1f);
    assert(pending.details.first == -1 && pending.details.second == -1);
    pending.kind = 3;
    std::strcpy(pending.details.name, "Milk");
    pending.details.first = 6;
    pending.state = 2;
    pending.count = 4;
    SaveBuffer<21> delivery;
    pending.Serialize(&delivery);
    assert(delivery.cursor == 21 && delivery.calls == 4);
    assert(delivery.bytes[0] == 3 && delivery.bytes[1] == 'M');
    assert(delivery.bytes[19] == 4 && delivery.bytes[20] == 2);
    ResetPendingAnimalOrder(&pending);
    assert(pending.details.name[0] == 0 && pending.state == 0);
    delivery.Rewind();
    pending.Serialize(&delivery);
    assert(std::strcmp(pending.details.name, "Milk") == 0 && pending.details.first == 6);
    assert(pending.kind == 3 && pending.count == 4 && pending.state == 2);

    static_assert(sizeof(AnimalOrders::Data) == 92, "Animal order name and date alignment");
    AnimalOrders orders;
    assert(orders.data.id == -1 && orders.data.first == -1 && orders.data.second == -1);
    assert(orders.data.date == 0xffffffff && orders.data.lastDate == 0xffffffff);
    assert(orders.data.secondDate == 0xffffffff && orders.data.flags == 0);
    orders.data.id = 50;
    orders.data.first = 51;
    orders.data.second = 52;
    orders.data.kind = 1;
    assert(GetOrderNoticeAnimalId(&orders, 0) == -1);
    for (int i = 0; i < 4; ++i) SetOrderNoticeFlag(&orders, i);
    assert(GetOrderNoticeAnimalId(&orders, 0) == 50);
    assert(GetOrderNoticeAnimalId(&orders, 2) == 51);
    orders.data.kind = 0;
    assert(GetOrderNoticeAnimalId(&orders, 3) == 52);

    SaveBuffer<92> stream;
    orders.Serialize(&stream);
    assert(stream.cursor == 92 && stream.calls == 1);
    AnimalOrders restored;
    stream.Rewind();
    restored.Serialize(&stream);
    assert(restored.data.flags == 15 && GetOrderNoticeAnimalId(&restored, 3) == 52);
    ClearAnimalOrderNotices(&restored, 50);
    assert(restored.data.flags == 12 && GetOrderNoticeAnimalId(&restored, 1) == -1);
    ClearAnimalOrderNotices(&restored, 51);
    assert(restored.data.flags == 0 && GetOrderNoticeAnimalId(&restored, 3) == -1);
}

static void checkSchedule() {
    OrderSchedule schedule;
    for (bool active : schedule.enabled) assert(!active);
    GameTime start;
    start.Set(0, 0, 0, 9, 23, 50, 0);
    SetAnimalSaleWindow(&schedule, start);
    assert(schedule.saleStart.ticks == start.ticks);
    assert(schedule.saleEnd.Season() == 1 && schedule.saleEnd.Day() == 0);
    assert(schedule.saleEnd.Hour() == 0 && schedule.saleEnd.Minute() == 20);
    assert(schedule.enabled[0] && schedule.enabled[1] && !schedule.enabled[2]);
    start.AddHours(1);
    SetAnimalDeliveryTime(&schedule, start);
    start.AddDays(1);
    SetShipmentSettlementWindow(&schedule, start);
    start.AddHours(2);
    SetFarmOrderPickupWindow(&schedule, start);

    SaveBuffer<36> stream;
    schedule.Serialize(&stream);
    assert(stream.calls == 15 && stream.cursor == sizeof(stream.bytes));
    const u32 ticks[] = {schedule.saleStart.ticks, schedule.saleEnd.ticks, schedule.delivery.ticks,
                         schedule.settlementStart.ticks, schedule.settlementEnd.ticks,
                         schedule.pickupStart.ticks, schedule.pickupEnd.ticks};
    assert(std::memcmp(stream.bytes, ticks, sizeof(ticks)) == 0);
    OrderSchedule restored;
    stream.Rewind();
    restored.Serialize(&stream);
    assert(restored.reset && restored.delivery.Hour() == 0);
    for (bool active : restored.enabled) assert(active);
    assert(restored.settlementEnd.ticks == restored.settlementStart.ticks + 30 * 600);
    assert(restored.pickupStart.ticks == start.ticks);
    assert(restored.pickupEnd.ticks == start.ticks + 30 * 600);
}

static void checkBroadcast() {
    gClock->Set(0, 0, 2, 3, 8, 0, 0);
    BroadcastSchedule schedule;
    assert(schedule.current.channel == 55 && schedule.current.program == 1);
    assert(schedule.current.offset == 4 && schedule.current.mode == 2);
    for (s16 choice : schedule.choices) assert(0 <= choice && choice <= 2);
    assert(0 <= schedule.current.nightIndex && schedule.current.nightIndex <= 23);
    schedule.history.seen[8] = true;
    schedule.history.episode[8] = 7;
    schedule.choices[1] = 2;
    SaveBuffer<46> stream;
    schedule.Serialize(&stream);
    assert(stream.cursor == 46 && stream.calls == 3);

    BroadcastSchedule restored;
    restored.limits[8] = 12;
    stream.Rewind();
    restored.Serialize(&stream);
    assert(restored.limits[8] == 12);
    assert(restored.history.seen[8] && restored.history.episode[8] == 7);
    assert(restored.choices[1] == 2 && restored.current.channel == 55);
    assert(restored.current.nightIndex == schedule.current.nightIndex);
    for (u32 hour = 0; hour < 24; ++hour) {
        gClock->Set(0, 0, 2, 3, hour, 0, 0);
        assert(GetCurrentBroadcastProgram(&restored) == (hour < 5 || hour >= 23 ? 2 : 1));
    }
}

static void checkAnimalCare() {
    FeedBarn barn;
    assert(barn.feed.value == 36000 && barn.maximum == 36000);
    for (const auto& stall : barn.stalls) {
        assert(stall.animal == -1 && stall.mode == 3 && !stall.enabled);
        assert(!stall.feed[0] && !stall.feed[1]);
    }
    barn.feed.Subtract(125);
    barn.stalls[7].animal = 56;
    barn.stalls[7].enabled = 1;
    barn.stalls[7].feed[1] = 2;
    CoopFeed coop;
    assert(coop.feed.value == 0 && coop.feed.maximum == 24000);
    coop.feed.Subtract(3);
    assert(coop.feed.value == 0);
    coop.feed.Set(30000);
    assert(coop.feed.value == 24000);
    coop.feed.Subtract(8);

    gClock->Set(1, 0, 2, 0, 12, 0, 0);
    EggIncubator egg;
    assert(!egg.active && egg.deadline.ticks == 0xffffffff);
    StartEggIncubation(&egg);
    assert(egg.active && !IsEggIncubationDue(&egg));
    assert(GetEggIncubationMinutesRemaining(&egg) == 7000);

    SaveBuffer<205> stream;
    barn.Transfer(&stream);
    assert(stream.cursor == 196 && stream.calls == 2);
    coop.Transfer(&stream);
    assert(stream.cursor == 200 && stream.calls == 3);
    egg.Transfer(&stream);
    assert(stream.cursor == 205 && stream.calls == 5);
    FeedBarn restored;
    CoopFeed restoredFeed;
    EggIncubator restoredEgg;
    stream.Rewind();
    restored.Transfer(&stream);
    restoredFeed.Transfer(&stream);
    restoredEgg.Transfer(&stream);
    assert(restored.feed.value == 35875 && restored.feed.maximum == 36000);
    assert(restored.stalls[7].animal == 56 && restored.stalls[7].enabled);
    assert(restored.stalls[7].feed[1] == 2);
    assert(restoredFeed.feed.value == 23992 && restoredFeed.feed.maximum == 24000);
    assert(restoredEgg.active && restoredEgg.deadline.ticks == egg.deadline.ticks);
    gClock->AddMinutes(7000);
    assert(IsEggIncubationDue(&restoredEgg));
    assert(GetEggIncubationMinutesRemaining(&restoredEgg) == 0);
    gClock->AddMinutes(9);
    assert(GetEggIncubationMinutesRemaining(&restoredEgg) == -9);
    ResetEggIncubation(&restoredEgg);
    assert(!restoredEgg.active && restoredEgg.deadline.ticks == 0xffffffff);
}

static void checkDigReport() {
    ReportRecord report;
    assert(report.total == 0 && report.result == 5);
    report.counts[127] = 83;
    report.fields[17] = 17;
    report.results[4] = 9;
    report.total = 276;
    report.active = 1;

    SaveBuffer<281> stream;
    report.Serialize(&stream);
    assert(stream.cursor == 279 && stream.calls == 3);
    assert(stream.bytes[273] == 17 && stream.bytes[278] == 9);
    SerializeDigAttempts(&report, &stream);
    assert(stream.cursor == 281 && stream.calls == 4);

    ReportRecord restored;
    stream.Rewind();
    restored.Serialize(&stream);
    assert(restored.counts[127] == 83 && restored.fields[17] == 17 && restored.results[4] == 9);
    assert(restored.total == 0 && restored.active == 0);
    SerializeDigAttempts(&restored, &stream);
    assert(restored.total == 276);
}

static void checkAffection() {
    Affection value;
    SetPartnerAffectionSlot(&value, 1);
    assert(value.type == 18 && GetPartnerAffectionLevel(&value) == 0);
    AdjustPartnerAffection(&value, 90);
    assert(GetPartnerAffectionLevel(&value) == 5);
    AdjustPartnerAffection(&value, 11);
    assert(value.points == 100);
    AdjustPartnerAffection(&value, -110);
    assert(value.points == 0);
    AdjustPartnerAffection(&value, 60);
    assert(MeetsPartnerAffectionThreshold(&value, 2));
    assert(!MeetsPartnerAffectionThreshold(&value, 3));
    assert(GetPartnerAffectionLevel(&value) == 3);

    PackedSaveBuffer<3> stream;
    value.flags.FillBytes(0x81);
    value.field1E = 4;
    SerializePartnerAffection(&value, &stream);
    assert(stream.cursor == 3 && stream.calls == 3);
    assert(stream.bytes[0] == 0x81 && stream.bytes[1] == 60 && stream.bytes[2] == 4);
    stream.Rewind();
    Affection restored;
    SetPartnerAffectionSlot(&restored, 0);
    SerializePartnerAffection(&restored, &stream);
    assert(restored.type == 10 && restored.points == 60 && restored.field1E == 4);
    assert(restored.flags.Get(0) && restored.flags.Get(7));
}

int main() {
    GameClock clock;
    checkProducts();
    checkLivestockQueue();
    checkOrders();
    checkSchedule();
    checkBroadcast();
    checkAnimalCare();
    checkDigReport();
    checkAffection();
}
