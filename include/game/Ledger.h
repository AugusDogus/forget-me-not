#ifndef GAME_LEDGER_H
#define GAME_LEDGER_H

#include "game/OrderList.h"
#include "game/Storage.h"

struct PackedStock : PackedArray {
    PackedStock() : PackedArray(10, sizeof(storage), storage, 0) {}

    virtual ~PackedStock() {}

    u8 storage[662];
};

struct ReportQuantities : PackedStock {
    ReportQuantities() {
        Clear();
    }

    virtual ~ReportQuantities() {}

#ifdef AWL_HOST
    Quantity operator[](u32 index) { return Quantity(PackedArray::operator[](index)); }
#else
    Quantity operator[](u32 index);
#endif
};

struct ReportStock : virtual SaveEntry {
    ReportStock();

    virtual ~ReportStock() {}

    virtual void Serialize(void*);

    ReportQuantities quantities;

    void Add(ReportStock& other);
#ifdef AWL_HOST
    bool HasProducts() const;
    bool HasCrops() const;
#endif
};

struct DailyStatement : virtual SaveEntry {
    ReportStock stock;
    OrderList orders;
    u32 ticks;
    s32 income;
    s32 expenses;
    s32 total;

    DailyStatement();
    virtual ~DailyStatement();
    virtual void Clear();
    virtual void Serialize(void*);

    DailyStatement& operator=(const DailyStatement& other);
    void Update();
    void CalculateTotals();
};

struct SeasonBalance : virtual SaveEntry {
    s32 income;
    s32 expenses;
    s32 total;

    SeasonBalance() {
        Clear();
    }

    void Clear() {
        income = 0;
        expenses = 0;
        total = 0;
    }

    virtual ~SeasonBalance();

    virtual void Serialize(void*);
};

struct PeriodStatement : virtual SaveEntry {
    ReportStock stock;
    BulkOrders orders;
    s32 income;
    s32 expenses;
    s32 total;

    PeriodStatement();
    virtual ~PeriodStatement();
    virtual void Serialize(void*);
};

struct Ledger : virtual SaveEntry {
    enum {
        DaysPerSeason = 10,
        SeasonsPerYear = 4,
        YearCount = 10,
        DaysPerYear = DaysPerSeason * SeasonsPerYear,
        SeasonCount = YearCount * SeasonsPerYear,
        DayCount = YearCount * DaysPerYear
    };

    Ledger();
    virtual ~Ledger();
    virtual void Serialize(void*);

    void SetDate(u32 year, u32 season, u32 day);
    void RecordDay(const ReportStock* stock, const OrderList* dayOrders);
    void ClearDays();
    bool ReadDay(DailyStatement* out, u32 day) const;
    bool ReadSeason(PeriodStatement* out, u32 year, u32 season);
    bool ReadToDate(PeriodStatement* out);
    void MergeDay(u32 day);
    void SumStock(ReportStock* out, u16 last);
    void CollectOrders(BulkOrders* out, u16 start, u16 count);
    void SumSeasons(SeasonBalance* out, u16 last) const;
    s32 IncomeToDate() const;

    DailyStatement days[DaysPerSeason];
    ReportStock stocks[SeasonCount];
    OrderList orders[DayCount];
    SeasonBalance seasons[SeasonCount];
    u32 day;
    u32 season;
    u32 year;
};

#endif
