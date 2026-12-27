#ifdef AWL_HOST
#include "game/BirdRecord.h"
#include "game/EventInterpreter.h"
#include "game/LinkManager.h"
#include "game/RoomObjects.h"
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#include "game/Scene.h"

// Native equivalents of the fixed-offset event accessors in Leaf8011.
extern "C" {
s32 GetEventTriggerType(const EventManager* manager) { return manager->type; }
u32 GetEventLinkRank(LinkManager* manager) { return manager->rank; }
u32 GetEventLinkResult(LinkManager* manager) { return manager->result; }
bool IsEventLinkFinished(LinkManager* manager) { return manager->finished; }
bool TestEventLinkCategory(LinkManager* manager, s32 index) {
    return index >= 0 && index < 4 && manager->categories[index] != 0;
}
u8 GetUnlockedRecordCount(const ResidentRecord* resident) { return resident->field12; }
u8 GetResidentScheduleIndex(const ResidentRecord* resident) { return resident->dailySchedule; }
EventFlags* GetSavedEventFlags(SaveGame* save) { return &save->eventFlags; }
s32 GetEventSpouseId(const SaveGame* save) { return save->spouse; }
ReportRecord* GetEventDigRecord(SaveGame* save) { return &save->report; }
UpgradeOrder* GetEventUpgradeOrder(SaveGame* save) { return &save->upgradeOrder; }
Barn* GetEventBarn(SaveGame* save) { return &save->barn; }
MapItemDataManager* GetEventMapItemRecords(SaveGame* save) { return &save->mapItems; }
EggIncubator* GetEventIncubator(SaveGame* save) { return &save->incubator; }
AnimalData* GetEventAnimalData(SaveGame* save) { return &save->animals; }
AnimalOrders* GetEventAnimalSaleFlags(SaveGame* save) { return &save->animalOrders; }
FishingData* GetEventFishingData(RuntimeState* state) { return &state->resource; }
u8 IsEventFishingActive(const RuntimeState* state) { return state->field3F1; }
void SetEventCabinetRequest(RuntimeState* state, s32 value) { state->field24 = value; }
s32 GetEventCabinetRequest(const RuntimeState* state) { return state->field24; }
void SetEventNameSlot(RuntimeState* state, s32 value) { state->field1C = value; }
s32 GetEventNameSlot(const RuntimeState* state) { return state->field1C; }
void SetNameEntryEventMode(RuntimeState* state, s32 value) { state->field20 = value; }
void SetEventChapterLoadBypass(RuntimeState* state, u8 value) { state->field56C = value != 0; }
s32 GetEventSceneMode(const SceneController* scenes) { return scenes->currentMode; }
s32 GetEventSceneId(const SceneController* scenes) { return scenes->currentScene; }
u8 IsRoomObjectAnimationFinished(const RoomPiece* object) { return object->finished; }
s32 GetEventAnimalSex(const AnimalRecord* animal) { return animal->sex; }
s32 GetEventAnimalVariant(const AnimalRecord* animal) { return animal->variant; }
s32 GetEventAnimalKind(const AnimalRecord* animal) { return animal->kind; }
u8 GetEventAffectionPoints(const Affection* affection) { return affection->points; }
u32 GetBirdEggItemId(const BirdData* bird) { return bird->eggId; }
}
#endif
#include "game/Field.h"
#include "game/Item.h"
#include "dolphin/types.h"

extern "C" s32 GetEventCounter(const void* self, s32 index) {
#ifdef AWL_HOST
    if (index < 0 || index >= EventFlags::CounterCount) return 0;
    return static_cast<const EventFlags*>(self)->counters[index];
#else
    return Field<s32[]>(self, 0x11C)[index];
#endif
}

extern "C" void PushEventFloat(void* self, f32 value) {
#ifdef AWL_HOST
    ScriptState* vm = static_cast<ScriptState*>(self);
    vm->Push(static_cast<s32>(value * (1 << vm->shift)));
#else
    s32 fixed = value * (1 << Field<s32>(self, 0x1B4));
    u8& depth = Field<u8>(self, 0x1B0);
    if (depth < 100) {
        Field<s32[]>(self, 0x20)[++depth] = fixed;
    }
#endif
}

extern "C" s32 GetEventTriggerArgument(const void* self, s32 index) {
#ifdef AWL_HOST
    const EventManager* manager = static_cast<const EventManager*>(self);
    return index == 0 ? manager->first : manager->second;
#else
    return Field<s32[]>(self, 0x456C)[index];
#endif
}

extern "C" s32 GetSavedActorRoom(const void* self, s32 index) {
#ifdef AWL_HOST
    return static_cast<const SaveGame*>(self)->rooms[index];
#else
    return Field<s32[]>(self, 0x2A290)[index];
#endif
}

extern "C" const ItemInfo** ConstructDialogueItem(const ItemInfo** self, s32 index) {
    *self = itemTable;
    *self = &itemTable[index];
    return self;
}

extern "C" void AdjustEventMoneyBalance(void* self, s32 delta) {
#ifdef AWL_HOST
    LimitedValue<s32>& amount = static_cast<Money*>(self)->amount;
    if (delta > amount.maximum - amount.value) {
        amount.value = amount.maximum;
    } else if (delta < amount.minimum - amount.value) {
        amount.value = amount.minimum;
    } else {
        amount.value += delta;
    }
#else
    s32& value = Field<s32>(self, 4);
    if (delta < 0) {
        s32 minimum = Field<s32>(self, 0xC);
        if (minimum - delta <= value) {
            value += delta;
        } else {
            value = minimum;
        }
    } else if (delta <= Field<s32>(self, 8) - value) {
        value += delta;
    } else {
        value = Field<s32>(self, 8);
    }
#endif
}

#ifndef AWL_HOST
extern "C" u8 TestEventLinkCategory(const u8* self, s32 index) {
    return self[index + 0x68];
}
#endif
