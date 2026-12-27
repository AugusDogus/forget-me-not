#include "game/Directions.h"
#include "game/Field.h"
#include "game/IdMapController.h"
#include "game/Random.h"
#include "game/ResidentTraits.h"
#include "game/RoomActors.h"
#include "game/Singleton.h"
#include "game/TextureBlocks.h"
#include "game/Weather.h"

inline WakeTime::~WakeTime() {}

#ifdef AWL_HOST
#include "game/FrameEvents.h"
#include "game/OrderManager.h"
#include "game/ResidentTask.h"
#include "game/SaveGame.h"

struct ResidentSleep : ResidentTask {};
#else
extern WakeTime* gClock;

struct OrderHeader {
    virtual ~OrderHeader();
};

struct OrderRecord : virtual OrderHeader {
    virtual ~OrderRecord();
    virtual void Clear();
};

struct OrderDetails : OrderRecord {
    char name[15];
    u8 reserved17[4];
    s8 saleId;
    char firstName[15];
    u8 breed;
    s8 first;
    s8 second;
    u8 kind;
    u8 reserved2F;
    s16 quantities[3];
    u16 tools;
    u16 upgrades;
};

struct OrderInputBase : virtual OrderDetails {
    virtual ~OrderInputBase();
    virtual void Clear();
};

struct OrderInput : OrderInputBase {
    OrderInput();
    virtual ~OrderInput();
    virtual void Clear();
    u8 reserved[0x18];
};

struct Save {
    u8 prefix[0x111DC];
    OrderInput input;
};

struct OrderManager;
struct OrderTimes;
struct ResidentStats;

struct ResidentSleep {
    s32 type;
    virtual ~ResidentSleep();
    Resident* resident;
};

#endif

inline ResidentTraits::~ResidentTraits() {}
inline ResidentSchedule::~ResidentSchedule() {}
inline ScheduleList::~ScheduleList() {}

#ifdef AWL_HOST
typedef IdCandidates ScheduleFilters;
#else
struct ScheduleFilters {
    ScheduleFilters() : count(0) {
        Reset();
    }

    virtual ~ScheduleFilters() {}

    void Reset();
    void Append(const u32& key);

    const u32& At(u32 i) const {
        return keys[i];
    }

    u32 count;
    u32 keys[8];
};
#endif

struct DeliverySlot {
    u8 mask;
    u8 startHour;
    u8 startMinute;
    u8 endHour;
    u8 endMinute;
    u16 schedule;
};

struct Requirement {
    u8 count;
    s8 flags[3];
};

static const Vec defaultBed = {0.0f, 0.0f, 0.0f};
static const Vec earlyBed = {-3.1f, 0.0f, -3.2f};
static const Vec laterBed = {-3.1f, 0.0f, -6.2f};
static const s8 childStyle[6][3] = {{13, 14, 15}, {13, 14, 15}, {16, 17, 18},
                                    {19, 20, 21}, {19, 20, 21}, {19, 20, 21}};
static const Vec spouseBed = {-2.9f, 0.0f, -7.0f};

static const DeliverySlot deliveries[16] = {
    {15, 14, 0, 15, 0, 0}, {14, 13, 0, 14, 0, 1},   {13, 13, 0, 14, 0, 1},  {11, 13, 0, 14, 0, 2},
    {7, 13, 0, 14, 0, 1},  {3, 13, 0, 14, 0, 2},    {9, 13, 0, 14, 0, 2},   {6, 13, 0, 14, 0, 1},
    {12, 13, 0, 14, 0, 1}, {10, 12, 30, 13, 30, 3}, {5, 11, 30, 12, 30, 4}, {2, 12, 0, 13, 0, 5},
    {8, 12, 0, 13, 0, 5},  {1, 11, 0, 12, 0, 6},    {4, 11, 0, 12, 0, 7},   {16, 11, 0, 12, 0, 6}};

static const s8 childSchedules[6][2][2] = {{{10, 12}, {11, 13}}, {{14, 16}, {15, 17}},
                                           {{22, 24}, {23, 25}}, {{18, 20}, {19, 21}},
                                           {{26, 28}, {27, 29}}, {{30, 32}, {31, 33}}};

static const Requirement requirements[34] = {
    {1, {4, 4, 4}},    {1, {5, 5, 5}},    {2, {3, 1, 1}},    {2, {3, 0, 0}},   {2, {2, 1, 1}},
    {2, {2, 0, 0}},    {1, {13, 13, 13}}, {1, {12, 12, 12}}, {2, {13, 0, 0}},  {2, {12, 0, 0}},
    {2, {6, 13, 13}},  {2, {6, 12, 12}},  {3, {6, 13, 0}},   {3, {6, 12, 0}},  {2, {7, 13, 13}},
    {2, {7, 12, 12}},  {3, {7, 13, 0}},   {3, {7, 12, 0}},   {2, {9, 13, 13}}, {2, {9, 12, 12}},
    {3, {9, 13, 0}},   {3, {9, 12, 0}},   {2, {8, 13, 13}},  {2, {8, 12, 12}}, {3, {8, 13, 0}},
    {3, {8, 12, 0}},   {2, {10, 13, 13}}, {2, {10, 12, 12}}, {3, {10, 13, 0}}, {3, {10, 12, 0}},
    {2, {11, 13, 13}}, {2, {11, 12, 12}}, {3, {11, 13, 0}},  {3, {11, 12, 0}}};

extern "C" {
extern const s8 lbl_8034A460[2][2];
extern const u8 lbl_8034A464, lbl_8034A465, lbl_8034A466, lbl_8034A467, lbl_8034A468;
extern u32 lbl_80346CC0, lbl_80346CC4, lbl_80346CC8, lbl_80346CCC;
extern u32 lbl_80346CD0, lbl_80346CD4, lbl_80346CD8, lbl_80346CDC;
extern u32 lbl_80346CE0, lbl_80346CE4, lbl_80346CE8, lbl_80346CEC;
extern u32 lbl_80346CF0;
#ifdef AWL_HOST
SleepSave* GetResidentSave(Resident*);
u8 SetResidentDailySchedule(SleepSave*, u8);
u8 SetResidentScheduleStep(SleepSave*, u8);
GameTime* SetResidentScheduleStartTime(SleepSave*, const GameTime&);
bool HasShippableBoxItems(const BoxOwner*);
bool HasAnimalSupplyOrders(const OrderList*);
void FlagUnshippableItems(void*);
#else
extern Save* gSaveGame;
extern OrderManager* gOrderManager;
SleepSave* GetResidentSave(Resident*);
void SetResidentDailySchedule(SleepSave*, s32);
void SetResidentScheduleStep(SleepSave*, s32);
WakeTime* SetResidentScheduleStartTime(SleepSave*, const WakeTime&);
bool HasShippableBoxItems(const void*);
bool HasAnimalSupplyOrders(const OrderDetails*);
void FlagUnshippableItems(OrderManager*);
void SetFarmOrderPickupWindow(OrderTimes*, const WakeTime&);
void SetAnimalSaleWindow(OrderTimes*, const WakeTime&);
void SetAnimalDeliveryTime(OrderTimes*, const WakeTime&);
void SetShipmentSettlementWindow(OrderTimes*, const WakeTime&);
u32 GetChildSkillInterest(const ResidentStats*, s32);
#endif
}

static inline u32 Roll(const u32& low, const u32& high) {
    return low + NextRandom() % (high - low + 1);
}

#ifndef AWL_HOST
static inline OrderDetails* Details(Save* data) {
    return &data->input;
}
#endif

extern "C" void SelectDailyResidentSchedule(ResidentSleep* self) {
    s32 id = self->resident->id;
    ResidentTraits traits(id);
#ifdef AWL_HOST
    GameClock* clock = gClock;
#else
    WakeTime* clock = Singleton<WakeTime, &gClock>::Instance();
#endif
    bool scheduled = traits.Scheduled(*clock);
    SleepSave* save = GetResidentSave(self->resident);
    SetResidentScheduleStep(save, 0);
    SetResidentScheduleStartTime(save, WakeTime(clock->Chapter(), clock->YearInChapter(), clock->Season(),
                               clock->Day(), 0, 0, 0));
    if (id == 7) {
#ifdef AWL_HOST
        const OrderList& order = gSaveGame->orderSelection;
        u32 mask = 0;
        if (HasShippableBoxItems(&gSaveGame->cropStorage) ||
            HasShippableBoxItems(&gSaveGame->productStorage)) {
            mask = shipmentMask;
        }
        if (order.data.purchase != OrderList::NoKind || order.data.service.slot != -1)
            mask |= animalOrderMask;
        if (order.data.tools || HasAnimalSupplyOrders(&order)) mask |= suppliesMask;
        if (order.data.sale.slot != -1) mask |= animalSaleMask;
        if (!mask && order.data.flags) mask |= upgradeMask;
        OrderSchedule* times = &gSaveGame->orderSchedule;
#else
        Save* data = Singleton<Save, &gSaveGame>::Instance();
        u32 mask = 0;
        if (HasShippableBoxItems(&Field<u8>(data, 0x111BC)) || HasShippableBoxItems(&Field<u8>(data, 0x1119C))) {
            mask = lbl_8034A464;
        }
        if (Details(data)->kind != 31 || Details(data)->first != -1) {
            mask |= lbl_8034A465;
        }
        if (Details(data)->tools || HasAnimalSupplyOrders(Details(data))) {
            mask |= lbl_8034A466;
        }
        if (Details(data)->saleId != -1) {
            mask |= lbl_8034A467;
        }
        if (!static_cast<u8>(mask) && Details(data)->upgrades) {
            mask |= lbl_8034A468;
        }
        OrderTimes* times = &Field<OrderTimes>(data, 0x11B08);
#endif
        OrderManager* manager = Singleton<OrderManager, &gOrderManager>::Instance();
        WakeTime base(clock->Chapter(), clock->YearInChapter(), clock->Season(), clock->Day(), 5,
                      10, 0);
        FlagUnshippableItems(manager);
        SetFarmOrderPickupWindow(times, base);
        if (static_cast<u8>(mask)) {
            for (u32 i = 0; i < 16; ++i) {
                const DeliverySlot& slot = deliveries[i];
                if (slot.mask == static_cast<u8>(mask)) {
                    SetResidentDailySchedule(save, slot.schedule);
                    WakeTime start(clock->Chapter(), clock->YearInChapter(), clock->Season(),
                                   clock->Day(), slot.startHour, slot.startMinute, 0);
                    WakeTime end(clock->Chapter(), clock->YearInChapter(), clock->Season(),
                                 clock->Day(), slot.endHour, slot.endMinute, 0);
                    SetAnimalSaleWindow(times, base);
                    SetAnimalDeliveryTime(times, start);
                    SetShipmentSettlementWindow(times, end);
                    return;
                }
            }
        }
        scheduled = true;
    }
    if (id == 8 && (clock->Season() == 0 || clock->Day() == 0)) {
        SetResidentDailySchedule(save, 0);
        return;
    }
    if (id == 27 && (clock->Season() == 2 || clock->Day() == 4)) {
        SetResidentDailySchedule(save, 0);
        return;
    }
    ScheduleList schedules(id);
    ScheduleFilters filters;
    if (save->mood < Roll(lbl_80346CC0, lbl_80346CC4)) {
        filters.Append(lbl_80346CC8);
    } else {
        s32 weather = gWeather->State();
        bool wet = weather == 3 || weather == 5;
        if (id != 1) {
            if (traits.WakeChance() > Roll(lbl_80346CCC, lbl_80346CD0) &&
                save->mood > Roll(lbl_80346CD4, lbl_80346CD8)) {
                filters.Append(lbl_80346CDC);
            } else if (wet) {
                filters.Append(scheduled ? 5 : 3);
            } else {
                filters.Append(scheduled ? 4 : 2);
            }
        } else {
#ifdef AWL_HOST
            ChildStats* stats = &gSaveGame->childStats;
#else
            ResidentStats* stats = &Field<ResidentStats>(gSaveGame, 0x14A68);
#endif
            u32 value = traits.Activity();
            s32 low;
            s32 rain = wet ? 1 : 0;
            if (value >= Roll(lbl_80346CE0, lbl_80346CE4)) {
                low = 0;
                rain = 0;
            } else {
                low = value <= Roll(lbl_80346CE8, lbl_80346CEC) ? 1 : 0;
            }
            bool qualified[6];
            qualified[0] = GetChildSkillInterest(stats, 0) >= 80;
            qualified[1] = GetChildSkillInterest(stats, 1) >= 80;
            qualified[2] = GetChildSkillInterest(stats, 3) >= 80;
            qualified[3] = GetChildSkillInterest(stats, 4) >= 80;
            qualified[4] = GetChildSkillInterest(stats, 2) >= 80;
            qualified[5] = GetChildSkillInterest(stats, 5) >= 80;
            for (u32 i = 0; i < 6; ++i) {
                if (qualified[i]) {
                    filters.Append(childSchedules[i][low][rain]);
                }
            }
            if (!filters.count) {
                filters.Append(lbl_8034A460[low][rain]);
            }
        }
    }
    IdCandidates choices;
    choices.Reset();
    for (u32 i = 0; i < schedules.Count(); ++i) {
        ResidentSchedule schedule(schedules.Get(i));
        if (!schedule.AllowsChapter(clock->Chapter())) {
            continue;
        }
        bool found = false;
        for (u32 j = 0; j < filters.count; ++j) {
            const Requirement& req = requirements[filters.At(j)];
            bool match = true;
            for (u32 k = 0; k < req.count; ++k) {
                if (!schedule.HasFlag(req.flags[k])) {
                    match = false;
                }
            }
            if (match) {
                found = true;
            }
        }
        if (!found) {
            continue;
        }
        if (choices.count < 32) {
            choices.Append(i);
        }
    }
    SetResidentDailySchedule(save, choices.count ? choices.At(Roll(lbl_80346CF0, choices.count - 1))
                                    : schedules.Count());
}
