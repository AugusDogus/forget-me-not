#include "game/Ledger.h"
#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/Item.h"
#include "game/Memory.h"
#include "game/ObjectBoxStorage.h"
#include "game/OrderList.inl"

inline OrderList::OrderList() {
    Clear();
}

inline OrderList::~OrderList() {}

void BulkOrders::Release() {
    if (purchases != NULL) {
        delete[] purchases;
        purchases = NULL;
    }
    if (services != NULL) {
        delete[] services;
        services = NULL;
    }
    if (sales != NULL) {
        delete[] sales;
        sales = NULL;
    }
    purchaseCapacity = 0;
    serviceCapacity = 0;
    saleCapacity = 0;
    Clear();
}

inline BulkOrders::~BulkOrders() {
    Release();
}

// Retail stores the two zero fill values in initialized small data.
#ifdef __MWERKS__
#pragma push
#pragma explicit_zero_data on
#endif
u32 lbl_80346BB8 = 0;
u32 lbl_80346BBC = 0;
#ifdef __MWERKS__
#pragma pop
#endif

#ifdef AWL_HOST
#include "game/SaveDataManager.h"

// The console uses SerializeShipmentStock for the same packed quantities.
// Define the key function here so Clang also emits the virtual base table.
void ReportStock::Serialize(void* out) {
    static_cast<SaveStream*>(out)->TransferBits(&quantities);
}

bool ReportStock::HasProducts() const {
    for (u32 i = 0; i < Stock::Products; ++i) {
        if (quantities.Get(i)) return true;
    }
    return false;
}

bool ReportStock::HasCrops() const {
    for (u32 i = Stock::Products; i < Stock::Products + Stock::Crops; ++i) {
        if (quantities.Get(i)) return true;
    }
    return false;
}
#endif

inline ReportStock::ReportStock() {
    quantities.Fill(lbl_80346BB8);
}

inline void ReportStock::Add(ReportStock& other) {
    s16 quantity;
    s16 amount;
    for (s32 i = 0; i < Stock::Count; ++i) {
        quantity = quantities[i].value;
        amount = other.quantities[i].value;
        quantity += amount;
        quantities[i] = quantity;
    }
}

DailyStatement::DailyStatement() : income(0), expenses(0), total(0) {
#ifdef AWL_HOST
    ticks = 0;
#endif
}

DailyStatement::~DailyStatement() {}

static inline s32 SupplyAt(u16 slot) {
    if (slot >= 3U) {
        return NoItem;
    }
    return AnimalSupplyIds[slot];
}

static inline s32 ToolAt(u16 slot) {
    if (slot >= 8U) {
        return NoItem;
    }
    return FarmToolIds[slot];
}

static inline s32 Price(s32 item) {
    return Field<u16>(&itemTable[item], 0xC);
}

extern "C" {
s32 GetAnimalPurchasePrice(s32 kind);
s32 GetAnimalOrderSalePrice(s32 kind);
s32 GetBreedingOrderPrice(u32 kind);
s32 GetFacilityPurchasePrice(s32 index);
}

inline void DailyStatement::CalculateTotals() {
    ReportQuantities& quantities = stock.quantities;
    s32 i;
    s32 revenue = 0;
#ifdef AWL_HOST
    // The remaining packed entries have no corresponding item ID.
    for (i = 0; i < Stock::Products + Stock::Crops; ++i) {
#else
    for (i = 0; i < Stock::Count; ++i) {
#endif
        s32 item;
        if (static_cast<unsigned int>(i) < Stock::Products) {
            item = ProductId(i);
        } else {
            item = CropId(i - Stock::Products);
        }
        s16 amount = quantities[i];
        s32 quantity = amount;
        if (quantity > 0) {
            revenue += quantity * (Price(item) * 5);
        }
    }
    income = revenue;

    s32 costs = 0;
    if (orders.data.purchase != OrderList::NoKind) {
        costs -= GetAnimalPurchasePrice(orders.data.purchase);
    }
    if (orders.data.service.kind != OrderList::NoKind && orders.data.service.partner == -1) {
        costs -= GetBreedingOrderPrice(orders.data.service.kind);
    }
    s32 j;
    for (j = 0; j < 3; ++j) {
        u16 slot = j;
        s32 item = SupplyAt(slot);
        s32 price = Price(item) * 10;
        s32 cost = orders.SupplyAmount(j);
        cost *= price;
        costs -= cost;
    }
    for (s32 tool = 0; tool < 8; ++tool) {
        if (orders.data.tools & (1 << tool)) {
            u16 slot = tool;
            costs -= Price(ToolAt(slot)) * 10;
        }
    }
    for (j = 0; j < 4; ++j) {
        if (orders.data.flags & (1 << j)) {
            costs -= GetFacilityPurchasePrice(j);
        }
    }
    expenses = costs;

    s32 sale = 0;
    if (orders.data.sale.kind != OrderList::NoKind) {
        sale = GetAnimalOrderSalePrice(orders.data.sale.kind);
    }
    income += sale;
    total = income + expenses;
}

void DailyStatement::Clear() {
    stock.quantities.Fill(lbl_80346BBC);
    orders.Clear();
    ticks = 0;
    income = 0;
    expenses = 0;
    total = 0;
}

DailyStatement& DailyStatement::operator=(const DailyStatement& other) {
    stock.quantities.Copy(other.stock.quantities);
    orders.Copy(other.orders);
    ticks = other.ticks;
    income = other.income;
    expenses = other.expenses;
    total = other.total;
    return *this;
}

PeriodStatement::PeriodStatement() : income(0), expenses(0), total(0) {}

PeriodStatement::~PeriodStatement() {
    orders.Release();
}

SeasonBalance::~SeasonBalance() {}

Ledger::Ledger() : day(0), season(0), year(0) {}

Ledger::~Ledger() {}

static inline u32 LimitIndex(u32 index, u32 last) {
    if (index < last) {
        return index;
    }
    return last;
}

void Ledger::SetDate(u32 year, u32 season, u32 day) {
    this->day = LimitIndex(day, DaysPerSeason - 1);
    this->season = LimitIndex(season, SeasonsPerYear - 1);
    this->year = LimitIndex(year, YearCount - 1);
}

void Ledger::RecordDay(const ReportStock* stock, const OrderList* dayOrders) {
    days[day].stock.quantities.Copy(stock->quantities);
    days[day].orders.Copy(*dayOrders);
    days[day].Update();
    MergeDay(day);
}

void Ledger::ClearDays() {
    for (s32 i = 0; i < DaysPerSeason; ++i) {
        days[i].Clear();
    }
}

bool Ledger::ReadDay(DailyStatement* out, u32 day) const {
    u32 index = DaysPerSeason - 1;
    if (day < DaysPerSeason - 1) {
        index = day;
    }
    out->stock.quantities.Copy(days[index].stock.quantities);
    out->orders.Copy(days[index].orders);
    out->income = days[index].income;
    out->expenses = days[index].expenses;
    out->total = days[index].total;
    return true;
}

bool Ledger::ReadSeason(PeriodStatement* out, u32 year, u32 season) {
    u32 index = LimitIndex(season + year * SeasonsPerYear, SeasonCount - 1);
    out->stock.quantities.Copy(stocks[index].quantities);
    out->income = seasons[index].income;
    out->expenses = seasons[index].expenses;
    out->total = seasons[index].total;
    u32 start = LimitIndex(season * DaysPerSeason + year * DaysPerYear, DayCount - 1);
    CollectOrders(&out->orders, start, DaysPerSeason);
    return true;
}

bool Ledger::ReadToDate(PeriodStatement* out) {
    SeasonBalance balance;
    GameClock* clock = GameClock::Instance();
    u32 year = clock->Year();
    u32 season = clock->Season();
    u16 last = season + year * SeasonsPerYear;
    u16 dayCount = clock->Day() + season * DaysPerSeason + year * DaysPerYear;
    SumStock(&out->stock, last);
    CollectOrders(&out->orders, 0, dayCount);
    SumSeasons(&balance, last);
    out->income = balance.income;
    out->expenses = balance.expenses;
    out->total = balance.total;
    return true;
}

void Ledger::MergeDay(u32 day) {
    u32 index = LimitIndex(season + year * SeasonsPerYear, SeasonCount - 1);
    u32 start = LimitIndex(season * DaysPerSeason + year * DaysPerYear, DayCount - 1);
    stocks[index].Add(days[day].stock);
    orders[start + day].Merge(days[day].orders);
    seasons[index].income += days[day].income;
    seasons[index].expenses += days[day].expenses;
    seasons[index].total += days[day].total;
}

void Ledger::SumStock(ReportStock* out, u16 last) {
    out->quantities.Fill(lbl_80346BBC);
    for (s32 i = 0; i <= last; ++i) {
        out->Add(stocks[i]);
    }
}

void Ledger::CollectOrders(BulkOrders* out, u16 start, u16 count) {
    OrderList* records = orders;
    out->Reserve(count, count, count);
    s32 i;
    s32 end = start + count;
    for (i = start; i < end; ++i) {
        out->Add(records[i]);
    }
}

void Ledger::SumSeasons(SeasonBalance* out, u16 last) const {
    out->Clear();
    for (s32 i = 0; i <= last; ++i) {
        out->income += seasons[i].income;
        out->expenses += seasons[i].expenses;
        out->total += seasons[i].total;
    }
}

s32 Ledger::IncomeToDate() const {
    GameClock* clock = gClock;
    SeasonBalance totals;
    u16 season = clock->Year() * SeasonsPerYear + clock->Season();
    SumSeasons(&totals, season);
    return totals.income;
}

void DailyStatement::Update() {
    CalculateTotals();
}

void DailyStatement::Serialize(void* data) {
    BoxStream* stream = static_cast<BoxStream*>(data);
    stock.Serialize(stream);
    orders.Serialize(stream);
    stream->Transfer(&ticks, sizeof(ticks));
    stream->Transfer(&income, sizeof(income));
    stream->Transfer(&expenses, sizeof(expenses));
    stream->Transfer(&total, sizeof(total));
}

void PeriodStatement::Serialize(void* data) {
    BoxStream* stream = static_cast<BoxStream*>(data);
    stock.Serialize(stream);
    orders.Serialize(stream);
    stream->Transfer(&income, sizeof(income));
    stream->Transfer(&expenses, sizeof(expenses));
    stream->Transfer(&total, sizeof(total));
}

void SeasonBalance::Serialize(void* data) {
    BoxStream* stream = static_cast<BoxStream*>(data);
    stream->Transfer(&income, sizeof(income));
    stream->Transfer(&expenses, sizeof(expenses));
    stream->Transfer(&total, sizeof(total));
}

void Ledger::Serialize(void* stream) {
    for (s32 i = 0; i < DaysPerSeason; ++i) {
        days[i].Serialize(stream);
    }
    for (s32 i = 0; i < SeasonCount; ++i) {
        stocks[i].Serialize(stream);
    }
    for (s32 i = 0; i < DayCount; ++i) {
        orders[i].Serialize(stream);
    }
    for (s32 i = 0; i < SeasonCount; ++i) {
        seasons[i].Serialize(stream);
    }
}
