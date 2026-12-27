#include "game/Field.h"
#include "game/GameTime.h"
#include "game/RoomActors.h"
#include "game/Storage.h"
#include "game/Task.h"

#ifdef AWL_HOST
#include "game/OrderList.inl"
#include "game/OrderManager.h"
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#else
struct EventStat {
    s32 value;
    s32 maximum;
    s32 minimum;

    void Set(s32 amount) {
        value = amount;
        if (value < minimum) {
            value = minimum;
        } else if (maximum < value) {
            value = maximum;
        }
    }
};
#endif

struct ResidentStats {
    explicit ResidentStats(s32 resident);

    virtual ~ResidentStats() {}

    s32 Attribute() const;
    u32 Rating() const;
    s32 id;
    const u8* params;
};

extern "C" {
#ifdef AWL_HOST
u32 ChangeResidentValue(ResidentSave*, s32, s32);
u8 SetResidentMood(ResidentSave*, s32);
s32 GetDeliveredToolId(const OrderManager*, s32);
#else
extern u8* gRuntimeState;
extern u8* gSaveGame;
extern void* gOrderManager;
bool HasAnimalSupplyOrders(void*);
s32 GetLedgerIncomeToDate(void*);
s32 GetResidentConversationCount(const ResidentSave*);
void ChangeResidentValue(ResidentSave*, s32, s32);
void SetResidentMood(ResidentSave*, s32);
u32 GetChildSkillAbility(void*, s32);
void SetChildSkillAbility(void*, s32, u32);
u8* GetActiveFarmOrder(void*);
s32 GetDeliveredToolId(void*);
#endif
u32 ResidentProfileValue(const ResidentSave*, s32);
bool HasHighCropAppraisalRating(s32);
bool HasLowCropAppraisalRating(s32);
bool HasShipmentStock(void*);
bool HasPendingAnimalPurchase(void*);
bool HasPendingBreedingOrder(void*);
bool HasPendingSupplyOrToolOrder(void*);
bool HasPendingFacilityOrder(void*);
bool HasPendingAnimalSale(void*);
}

extern "C" void SetEventProperty(s32 property, s32 index, s32 value) {
#ifdef AWL_HOST
    SaveGame* save = gSaveGame;
    switch (property) {
    case 10:
        save->flag299AB = value != 0;
        break;
    case 11:
        save->facility3 = value != 0;
        break;
    case 12:
        gRuntimeState->field3F3 = value != 0;
        break;
    case 19:
        save->flag299AE = value != 0;
        break;
    case 23:
        save->player.staminaResting = value != 0;
        break;
    case 24:
        save->player.stamina.Set(value);
        break;
    case 25:
        save->player.mood.Set(value);
        break;
    case 28:
    case 29:
    case 30:
    case 31:
    case 32:
    case 33:
        SetChildSkillAbility(&save->childStats, property - 28, value);
        break;
    case 44:
        save->eventFlags.story.Set(index, value != 0);
        break;
#else
    u8* state = gRuntimeState;
    u8* save = gSaveGame;
    switch (property) {
    case 10:
        Field<bool>(save, 0x299AB) = value != 0;
        break;
    case 11:
        Field<bool>(save, 0x299A7) = value != 0;
        break;
    case 12:
        Field<bool>(state, 0x3F3) = value != 0;
        break;
    case 19:
        Field<bool>(save, 0x299AE) = value != 0;
        break;
    case 23:
        Field<bool>(save, 0x11CEC) = value != 0;
        break;
    case 24:
        Field<EventStat>(save, 0x11B84).Set(value);
        break;
    case 25:
        Field<EventStat>(save, 0x11BA0).Set(value);
        break;
    case 28:
        SetChildSkillAbility(save + 0x14A68, 0, value);
        break;
    case 29:
        SetChildSkillAbility(save + 0x14A68, 1, value);
        break;
    case 30:
        SetChildSkillAbility(save + 0x14A68, 2, value);
        break;
    case 31:
        SetChildSkillAbility(save + 0x14A68, 3, value);
        break;
    case 32:
        SetChildSkillAbility(save + 0x14A68, 4, value);
        break;
    case 33:
        SetChildSkillAbility(save + 0x14A68, 5, value);
        break;
    case 44: {
        u8* data = save + 0x11B58;
        if (value == 0) {
            Field<PriorityMask>(data, 0x524)[index].value = 0;
        } else {
            Field<PriorityMask>(data, 0x524)[index].Set();
        }
        break;
    }
#endif
    case 49:
        SetResidentMood(SavedResident(save, index), value);
        break;
    case 54:
        value -= ResidentProfileValue(SavedResident(save, 1), index);
        ChangeResidentValue(SavedResident(save, 1), index, value);
        break;
    }
}

extern "C" s32 GetEventProperty(s32 property, s32 index) {
    s32 result;
#ifdef AWL_HOST
    RuntimeState* state = gRuntimeState;
    SaveGame* save = gSaveGame;
    switch (property) {
    case 0: return save->ledger.IncomeToDate();
    case 1: return ActiveFarmOrder().stock.HasCrops();
    case 2: return ActiveFarmOrder().stock.HasProducts();
    case 3: return ActiveFarmOrder().orders.HasSupplies();
    case 4: return ActiveFarmOrder().orders.data.sale.slot != -1;
    case 5: return index >= 0 && index < 3 ? GetDeliveredToolId(gOrderManager, index) : 0;
    case 6: return save->orderSchedule.pickupEnd.Hour();
    case 7: return save->orderSchedule.pickupEnd.Minute() + 1;
    case 8: return save->orderSchedule.settlementStart.Hour();
    case 9: return save->orderSchedule.settlementStart.Minute();
#else
    u8* state = gRuntimeState;
    u8* save = gSaveGame;
    switch (property) {
    case 0:
        result = GetLedgerIncomeToDate(save + 0x1578);
        break;
    case 1:
        result = Field<Stock>(GetActiveFarmOrder(save + 0x11B58), 4).HasCrops();
        break;
    case 2:
        result = Field<Stock>(GetActiveFarmOrder(save + 0x11B58), 4).HasProducts();
        break;
    case 3:
        result = HasAnimalSupplyOrders(GetActiveFarmOrder(save + 0x11B58) + 0x2C4);
        break;
    case 4:
        result = Field<s8>(GetActiveFarmOrder(save + 0x11B58), 0x2DF) != -1;
        break;
    case 5:
        result = GetDeliveredToolId(gOrderManager);
        break;
    case 6:
        result = Field<GameTime>(save, 0x11B40).Hour();
        break;
    case 7:
        result = Field<GameTime>(save, 0x11B40).Minute() + 1;
        break;
    case 8:
        result = Field<GameTime>(save, 0x11B28).Hour();
        break;
    case 9:
        result = Field<GameTime>(save, 0x11B28).Minute();
        break;
#endif
    case 13:
        result = HasShipmentStock(gOrderManager);
        break;
    case 14:
        result = HasPendingAnimalPurchase(gOrderManager);
        break;
    case 15:
        result = HasPendingBreedingOrder(gOrderManager);
        break;
    case 16:
        result = HasPendingSupplyOrToolOrder(gOrderManager);
        break;
    case 17:
        result = HasPendingFacilityOrder(gOrderManager);
        break;
    case 18:
        result = HasPendingAnimalSale(gOrderManager);
        break;
#ifdef AWL_HOST
    case 19: return save->flag299AE;
    case 20: return state->field3C;
    case 21: return state->field40;
    case 22: return state->field44;
    case 23: return save->player.staminaResting;
    case 24: return save->player.stamina.value;
    case 25: return save->player.mood.value;
    case 26: return save->player.farmingSkill.level;
    case 27: return ResidentStats(1).Rating();
    case 28:
    case 29:
    case 30:
    case 31:
    case 32:
    case 33: return GetChildSkillAbility(&save->childStats, property - 28);
    case 34: return state->field540;
    case 35: return state->field544;
    case 36: return state->field548;
    case 37: return state->field545;
    case 38: return state->field546;
    case 39: return save->report.hasTablet;
    case 40: return save->report.findCount;
    case 41: return save->report.lastFind;
    case 42: return save->report.addedAll;
    case 44: return save->eventFlags.story.Test(index);
    case 45: return HasHighCropAppraisalRating(index);
    case 46: return HasLowCropAppraisalRating(index);
#else
    case 19:
        result = Field<bool>(save, 0x299AE);
        break;
    case 20:
        result = Field<s32>(state, 0x3C);
        break;
    case 21:
        result = Field<s32>(state, 0x40);
        break;
    case 22:
        result = Field<s32>(state, 0x44);
        break;
    case 45:
        result = HasHighCropAppraisalRating(index);
        break;
    case 46:
        result = HasLowCropAppraisalRating(index);
        break;
    case 23:
        result = Field<bool>(save, 0x11CEC);
        break;
    case 24:
        result = Field<EventStat>(save, 0x11B84).value;
        break;
    case 25:
        result = Field<EventStat>(save, 0x11BA0).value;
        break;
    case 26:
        result = Field<u8>(save, 0x11BB2);
        break;
    case 27:
        result = ResidentStats(1).Rating();
        break;
    case 28:
        result = GetChildSkillAbility(save + 0x14A68, 0);
        break;
    case 29:
        result = GetChildSkillAbility(save + 0x14A68, 1);
        break;
    case 30:
        result = GetChildSkillAbility(save + 0x14A68, 2);
        break;
    case 31:
        result = GetChildSkillAbility(save + 0x14A68, 3);
        break;
    case 32:
        result = GetChildSkillAbility(save + 0x14A68, 4);
        break;
    case 33:
        result = GetChildSkillAbility(save + 0x14A68, 5);
        break;
    case 34:
        result = Field<s32>(state, 0x540);
        break;
    case 35:
        result = Field<u8>(state, 0x544);
        break;
    case 36:
        result = Field<s32>(state, 0x548);
        break;
    case 37:
        result = Field<u8>(state, 0x545);
        break;
    case 38:
        result = Field<u8>(state, 0x546);
        break;
    case 44:
        result = Field<PackedArray>(save, 0x1207C).Get(index) != 0;
        break;
    case 39:
        result = Field<u8>(save, 0x14D37);
        break;
    case 40:
        result = Field<s32>(save, 0x14D3C);
        break;
    case 41:
        result = Field<s32>(save, 0x14D40);
        break;
    case 42:
        result = Field<u8>(save, 0x14D38);
        break;
#endif
    case 47:
        result = ResidentProfileValue(SavedResident(save, index), 0);
        break;
    case 48:
        result = ResidentStats(index).Attribute();
        break;
    case 49:
#ifdef AWL_HOST
        return SavedResident(save, index)->mood;
    case 50: return SavedResident(save, index)->talkCount;
    case 51: return save->eventFlags.active.Test(index);
    case 52:
        return index >= 0 && index < EventFlags::CounterCount ? save->eventFlags.counters[index] : 0;
    case 53: return save->eventFlags.completed.Test(index);
#else
        result = SavedResident(save, index)->field00[7];
        break;
    case 50:
        result = GetResidentConversationCount(SavedResident(save, index));
        break;
    case 51:
        result = Field<PackedArray>(save, 0x1213C).Get(index) != 0;
        break;
    case 52:
        result = (&Field<s32>(save, 0x12194))[index];
        break;
    case 53:
        result = Field<PackedArray>(save, 0x120A4).Get(index) != 0;
        break;
#endif
    case 54:
        result = ResidentProfileValue(SavedResident(save, 1), index);
        break;
    default:
        result = 0;
        break;
    }
    return result;
}
