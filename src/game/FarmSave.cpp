#include "game/BroadcastSchedule.h"
#include "game/CookingSkill.h"
#include "game/CropLedger.h"
#include "game/FarmOrders.h"
#include "game/Field.h"
#include "game/ObjectBoxStorage.h"
#include "game/OrderList.h"
#include "game/ProductQueue.h"
#include "game/ReportRecord.h"
#include "game/SaveDataManager.h"
#include "game/Storage.h"
#include "game/ToolRack.h"
#ifdef AWL_HOST
#include "game/InventorySave.h"
#endif

extern "C" void SerializeShipmentStock(Stock* stock, SaveStream* stream) {
    stream->TransferBits(&stock->quantities);
}

#ifndef AWL_HOST
extern "C" void SerializeOwnedItemBox(void* owner, BoxStream* stream) {
    Field<ObjectBoxStorage*>(owner, 8)->Transfer(stream);
}
#endif

#ifdef AWL_HOST
void SupplyStock::Serialize(void* out) {
    static_cast<SaveStream*>(out)->Transfer(counts, sizeof(counts));
}
#else
extern "C" void SerializeSupplyStock(AnimalSupplies* supplies, SaveStream* stream) {
    stream->Transfer(supplies->counts, sizeof(supplies->counts));
}
#endif

void OrderList::Serialize(void* out) {
    static_cast<SaveStream*>(out)->Transfer(&data, sizeof(data));
}

#ifdef AWL_HOST
void SavedTools::Serialize(void* out) {
    static_cast<SaveStream*>(out)->Transfer(flags, sizeof(flags));
}

void CollectionBox::Serialize(void* out) {
    static_cast<SaveStream*>(out)->Transfer(collected, sizeof(collected));
    ItemBox::Serialize(out);
}
#else
extern "C" void SerializeToolRackFlags(ToolRack* rack, SaveStream* stream) {
    stream->Transfer(rack->flags, sizeof(rack->flags));
}

extern "C" void SerializeCollectionBox(SpecialItemBox* box, SaveStream* stream) {
    stream->Transfer(box->collected, sizeof(box->collected));
    stream->Transfer(box->entries, box->capacity * sizeof(ItemSlot));
}
#endif

void ProductQueue::Serialize(void* out) {
    SaveStream* stream = static_cast<SaveStream*>(out);
    stream->Transfer(values, sizeof(values));
    stream->Transfer(&head, sizeof(head));
    stream->Transfer(&tail, sizeof(tail));
}

void BroadcastSchedule::Serialize(void* out) {
    SaveStream* stream = static_cast<SaveStream*>(out);
    stream->Transfer(choices, sizeof(choices));
    stream->Transfer(&history, sizeof(history));
    stream->Transfer(&current, sizeof(current));
}

void UpgradeOrder::Serialize(void* out) {
    SaveStream* stream = static_cast<SaveStream*>(out);
    stream->Transfer(&state, sizeof(state));
    stream->Transfer(&count, sizeof(count));
    stream->Transfer(&active, sizeof(active));
}

void AnimalOrders::Serialize(void* out) {
    static_cast<SaveStream*>(out)->Transfer(&data, sizeof(data));
}

void PendingOrder::Serialize(void* out) {
    SaveStream* stream = static_cast<SaveStream*>(out);
    stream->Transfer(&kind, sizeof(kind));
    stream->Transfer(&details, sizeof(details));
    stream->Transfer(&count, sizeof(count));
    stream->Transfer(&state, sizeof(state));
}

static inline void TransferTime(SaveStream* stream, GameTime& time) {
    stream->TransferInt(reinterpret_cast<s32*>(&time.ticks));
}

void OrderSchedule::Serialize(void* out) {
    SaveStream* stream = static_cast<SaveStream*>(out);
    TransferTime(stream, saleStart);
    TransferTime(stream, saleEnd);
    TransferTime(stream, delivery);
    TransferTime(stream, settlementStart);
    TransferTime(stream, settlementEnd);
    TransferTime(stream, pickupStart);
    TransferTime(stream, pickupEnd);
    stream->Transfer(&reset, sizeof(reset));
    stream->Transfer(&enabled[0], sizeof(enabled[0]));
    stream->Transfer(&enabled[1], sizeof(enabled[1]));
    stream->Transfer(&enabled[2], sizeof(enabled[2]));
    stream->Transfer(&enabled[3], sizeof(enabled[3]));
    stream->Transfer(&enabled[4], sizeof(enabled[4]));
    stream->Transfer(&enabled[5], sizeof(enabled[5]));
    stream->Transfer(&enabled[6], sizeof(enabled[6]));
}

void CropLedger::Serialize(void* out) {
    SaveStream* stream = static_cast<SaveStream*>(out);
    stream->TransferBits(&species);
    stream->Transfer(&first.value, sizeof(first.value));
    stream->Transfer(&second.value, sizeof(second.value));
    stream->Transfer(&third.value, sizeof(third.value));
    stream->Transfer(&fourth.value, sizeof(fourth.value));
    stream->Transfer(&timer, sizeof(timer));
    stream->Transfer(&active, sizeof(active));
}

void ReportRecord::Serialize(void* out) {
    SaveStream* stream = static_cast<SaveStream*>(out);
    stream->Transfer(counts, sizeof(counts));
    stream->Transfer(fields, sizeof(fields));
    stream->Transfer(results, sizeof(results));
}

// The total lives in a separate part of the save slot.
extern "C" void SerializeDigAttempts(ReportRecord* report, SaveStream* stream) {
    stream->Transfer(&report->total, sizeof(report->total));
}

extern "C" void SerializeSavedDishes(DishHistory* history, SaveStream* stream) {
    stream->Transfer(history->made, sizeof(history->made));
}
