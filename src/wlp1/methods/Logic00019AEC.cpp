#ifdef AWL_HOST
#include "game/Memory.h"
#include "game/OrderCatalog.h"
#include "game/SoundPlayback.h"
#include "wlp1/ShopTabs.h"

extern "C" {
extern void* gMessageBank;
extern Agc registerIconGraphics;
const u8* GetMessageText(void*, u32, u32);
void SetClippedLabelItem(ClippedLabel*, s32);
s32 ShowClippedLabel(ClippedLabel*);
void HideClippedLabel(ClippedLabel*);
void FormatMenuTransactionCaption(NamedLabel*);
void SetMenuCaptionName(NamedLabel*, const MenuTextBuffer*);
void SetMenuCaptionAmount(NamedLabel*, u32);
void ApplyMenuCaptionName(NamedLabel*);
void ClearMenuIcon(MenuIcon*);
void SetMenuIconGraphics(MenuIcon*, Agc*, u16, u16, u8);
s32 GetAnimalPurchasePrice(s32);
s32 GetAnimalOrderSalePrice(s32);
s32 GetBreedingOrderPrice(u32);
s32 GetFacilityPurchasePrice(s32);
const FarmOrders::CatalogEntry* GetAnimalCatalogEntry(s32);
const FarmOrders::CatalogEntry* GetBreedingCatalogEntry();
const FarmOrders::CatalogEntry* GetFacilityCatalogEntry(s32);
MenuTextBuffer* GetOrderAnimalDisplayName(MenuTextBuffer*, s32);
MenuTextBuffer* FormatOrderAnimalNameBySex(MenuTextBuffer*, const u8*, s32);
MenuTextBuffer* GetMenuYearLabels();
Spinner* SetSpinnerSelection(Spinner*, s32);
void RefreshRegisterSeason(ShopMenu*);
s16 CountFarmOrderEntries(const OrderList*);
s16 CountBulkOrderEntries(const BulkOrders*);
}

namespace Register {
static void AppendService(Record*& record, const Service& service) {
    *record = Record(Order, service.kind);
    record->SetName(service.name);
    record->waived = service.partner != -1;
    ++record;
}

static void AppendSale(Record*& record, const ::Sale& sale) {
    *record = Record(Sale, sale.kind);
    record->SetName(sale.name);
    ++record;
}

static void AppendSupplies(Record*& record, const s16* supplies, u16 tools, u16 upgrades) {
    for (s32 i = 0; i < 3; ++i) {
        if (supplies[i] > 0) *record++ = Record(Supply, AnimalSupplyId(i), supplies[i]);
    }
    for (s32 i = 0; i < 8; ++i) {
        if (tools & (1 << i)) *record++ = Record(Supply, FarmToolId(i), 1);
    }
    for (s32 i = 0; i < 4; ++i) {
        if (upgrades & (1 << i)) *record++ = Record(Upgrade, i);
    }
}

extern "C" void BuildRegisterRecords(ShopMenu* menu, s32 year, s32 season, s32 day) {
    delete[] menu->records;
    switch (menu->category) {
    case Daily: menu->ledger->ReadDay(&menu->daily, day); break;
    case Seasonal: menu->ledger->ReadSeason(&menu->summary, year, season); break;
    case Overall: menu->ledger->ReadToDate(&menu->summary); break;
    }
    const bool daily = menu->category == Daily;
    const ReportStock& stock = daily ? menu->daily.stock : menu->summary.stock;
    s32 count = daily ? CountFarmOrderEntries(&menu->daily.orders)
                      : CountBulkOrderEntries(&menu->summary.orders);
    for (s32 i = 0; i < Stock::Count; ++i) {
        if (stock.quantities.Get(i)) ++count;
    }
    // Retail adds a full page and the remainder, even for an empty report.
    menu->count = count + count % 32 + 32;
    menu->records = new ("ConsoleRegister.cpp", 1259) Record[menu->count];
    Record* record = menu->records;
    // The final 84 packed slots have no corresponding item ID.
    for (s32 i = 0; i < Stock::Products + Stock::Crops; ++i) {
        s16 quantity = stock.quantities.Get(i);
        if (!quantity) continue;
        s32 item = i < Stock::Products ? ProductId(i) : CropId(i - Stock::Products);
        if (item != NoItem) *record++ = Record(Product, item, quantity);
    }
    if (daily) {
        const OrderList::Data& orders = menu->daily.orders.data;
        if (orders.purchase != OrderList::NoKind) *record++ = Record(Purchase, orders.purchase);
        if (orders.service.slot != -1) AppendService(record, orders.service);
        AppendSupplies(record, orders.supplies, orders.tools, orders.flags);
        if (orders.sale.slot != -1 && orders.sale.kind != OrderList::NoKind) AppendSale(record, orders.sale);
    } else {
        const BulkOrders& orders = menu->summary.orders;
        for (u16 i = 0; i < orders.purchaseCount; ++i) *record++ = Record(Purchase, orders.purchases[i]);
        for (u16 i = 0; i < orders.serviceCount; ++i) AppendService(record, orders.services[i]);
        AppendSupplies(record, orders.supplies, orders.tools, orders.flags);
        for (u16 i = 0; i < orders.saleCount; ++i) AppendSale(record, orders.sales[i]);
    }
}

extern "C" void RefreshRegisterPageIcons(ShopMenu* menu) {
    for (s32 i = 0; i < 32; ++i) {
        MenuIcon& icon = menu->icons[i];
        const Record& record = menu->records[menu->page * 32 + i];
        ClearMenuIcon(&icon);
        icon.background.Select(8);
        const FarmOrders::CatalogEntry* data = NULL;
        switch (record.type) {
        case Empty: continue;
        case Product:
        case Supply:
            SetMenuIconItem(&icon, record.id);
            SetMenuIconQuantity(&icon, record.quantity);
            break;
        case Purchase:
        case Sale: data = GetAnimalCatalogEntry(record.id); break;
        case Order: data = GetBreedingCatalogEntry(); break;
        case Upgrade: data = GetFacilityCatalogEntry(record.id); break;
        }
        if (data) {
            SetMenuIconGraphics(&icon, &registerIconGraphics, data->root, data->group, data->frame);
            SetMenuIconQuantity(&icon, 1);
        }
        icon.background.Select(record.type == Product ? 6 : 7);
    }
}

static void SetTransaction(NamedLabel& cursor, const Record& record) {
    TemporaryMenuText name;
    cursor.box.root = record.type == Product ? 3 : 2;
    s32 amount = 0;
    switch (record.type) {
    case Product:
    case Supply:
        SetClippedLabelItem(&cursor, record.id);
        amount = static_cast<u16>(itemTable[record.id].price) * record.quantity *
                 (record.type == Product ? 5 : -10);
        break;
    case Purchase:
        SetMenuCaptionName(&cursor, GetOrderAnimalDisplayName(&name, record.id));
        amount = -GetAnimalPurchasePrice(record.id);
        break;
    case Order:
    case Sale:
        SetMenuCaptionName(&cursor, FormatOrderAnimalNameBySex(&name, record.name, record.id));
        if (record.type == Sale) amount = GetAnimalOrderSalePrice(record.id);
        else if (!record.waived) amount = -GetBreedingOrderPrice(record.id);
        break;
    case Upgrade: {
        const FarmOrders::CatalogEntry* data = GetFacilityCatalogEntry(record.id);
        AssignTemporaryTextMessage(&name, GetMessageText(gMessageBank, data->messageBank, data->messageIndex));
        SetMenuCaptionName(&cursor, &name);
        amount = -GetFacilityPurchasePrice(record.id);
        break;
    }
    case Empty: return;
    }
    SetMenuCaptionAmount(&cursor, amount);
    if (record.type != Product && record.type != Supply) ApplyMenuCaptionName(&cursor);
    FormatMenuTransactionCaption(&cursor);
}

extern "C" void RefreshRegisterCursorDetails(ShopMenu* menu) {
    const ShopButton& button = *menu->current;
    NamedLabel& cursor = menu->cursor;
    cursor.enabled = false;
    if (button.flags == 1 && button.message) {
        TemporaryMenuText caption(GetMessageText(gMessageBank, 0x41, button.message));
        SetMenuCaptionName(&cursor, &caption);
        ApplyMenuCaptionName(&cursor);
        cursor.enabled = true;
    } else if (button.flags != 1 && button.id < 32) {
        const Record& record = menu->records[menu->page * 32 + button.id];
        if (record.type != Empty) {
            SetTransaction(cursor, record);
            cursor.enabled = true;
        }
    }
    if (cursor.enabled) ShowClippedLabel(&cursor);
    else HideClippedLabel(&cursor);
}

extern "C" void OpenRegisterDatePicker(ShopMenu* menu) {
    u8 id = menu->current->id;
    if (menu->category == Daily && id == 33) {
        if (menu->lastDay > 0) {
            menu->picker.SetRange(menu->lastDay + 1, 1, menu->day + 1);
            menu->picker.enabled = true;
        } else {
            PlaySoundEffect(menu->audio, 2, NULL);
        }
    } else if (menu->category == Seasonal && (id == 32 || id == 33)) {
        const bool year = id == 32;
        const s32 seasons = menu->year == menu->lastYear ? menu->lastSeason + 1 : Ledger::SeasonsPerYear;
        if (menu->season >= seasons) {
            RefreshRegisterSeason(menu);
        }
        const s32 count = year ? menu->lastYear + 1 : seasons;
        if (count <= 1) {
            PlaySoundEffect(menu->audio, 2, NULL);
            return;
        }
        Spinner& spinner = menu->spinner;
        spinner.SetOptions(year ? GetMenuYearLabels() : menu->names, count);
        SetSpinnerSelection(&spinner, year ? menu->year : menu->season);
        const Point point = Position(year ? 9 : 10);
        spinner.SetPosition(&point);
        spinner.SetDepth(800.0f);
        spinner.enabled = spinner.options != NULL;
    }
}
} // namespace Register

#else
#include "game/Directions.h"
#include "game/FrameSelection.h"
#include "game/Item.h"
#include "game/Memory.h"
#include "game/Storage.h"
#include "game/Field.h"
#include "game/Virtual.h"

extern "C" void* memcpy(void*, const void*, size_t);

namespace Register {
struct Text {
    u32 data[3];
    Text();
    Text(const u8*);
    ~Text();
};

struct IconStyle {
    virtual void Reserved08();
    virtual void Reserved0C();
    virtual void Reserved10();
    virtual void Reserved14();
    virtual void Reserved18();
    virtual void Reserved1C();
    virtual void Reserved20();
    virtual void Set(s32);
};

struct Icon {
    u8 data[8];
    IconStyle style;
    u8 data0C[0x1E8 - 0xC];
    s32 item;
    s32 slot;
    s32 quantity;
    u8 field1F4[0x250 - 0x1F4];
};

struct Button {
    u8 id;
    Icon* icon;
    u8 field08[0x28];
    u8 type;
    u16 label;
    u16 field34;
};

enum RecordType { Empty, Product, Purchase, Order, Supply, Upgrade, Sale };

struct Record {
    s32 id;
    u8* name;
    s16 quantity;
    u8 type;
    u8 waived;

    Record();
    ~Record();

    void Clear() {
        id = 0;
        quantity = 0;
        type = Empty;
        name = NULL;
        waived = 0;
    }

    void AllocateName() {
        if (name != NULL) {
            delete[] name;
            name = NULL;
        }
        name = new ("ConsoleRegister.h", 72) u8[15];
    }

    void SetName(const u8* nameData) {
        const u8* source = nameData;
        if (name == NULL) {
            AllocateName();
        }
        memcpy(name, source, 15);
    }
};

struct Cursor {
    u8 field00[0x214];
    s32 mode;
    u8 field218[0x255 - 0x218];
    u8 visible;
    u8 field256[0x284 - 0x256];
};

struct IconData {
    u16 root;
    u16 group;
    u8 frame;
    u8 field05;
    u8 messageGroup;
    s32 message;
};

struct Point {
    f32 x, y;
};

struct AnimalOrder {
    u8 name[15];
    u8 id;
    s8 slot;
    s8 status;
};

struct AnimalSale {
    u8 name[15];
    u8 field0F[3];
    u8 id;
    s8 slot;
};

struct DayData {
    u8 field00[8];
    AnimalSale sale;
    AnimalOrder order;
    u8 purchase;
    u8 field2F;
    s16 supplies[3];
    u16 tools;
    u16 upgrades;
};

struct SummaryData {
    u8 field00[0x10];
    s16 supplies[3];
    u16 tools;
    u16 upgrades;
    u8 field1A[0xC];
    u16 purchaseCount;
    u16 orderCount;
    u16 saleCount;
};

struct DayReport {
    u32 field00;
    Stock stock;
    u8 stockPadding[0x2C0 - sizeof(Stock)];
    DayData extra;
    u8 field300[0x324 - 0x2C4 - sizeof(DayData)];
};

struct SummaryReport {
    u32 field00;
    Stock stock;
    u8 stockPadding[0x2C0 - sizeof(Stock)];
    SummaryData extra;
    u8 field2F0[0x310 - 0x2C4 - sizeof(SummaryData)];
};

enum Category { Daily, Seasonal, Overall };

struct Menu {
    u8 prefix[0x9C0];
    Button* selected;
    Text seasons[4];
    u8 field9F4[0x1A50 - 0x9F4];
    Cursor cursor;
    u8 list[0x1EC8 - 0x1CD4];
    u8 number[0x27AC - 0x1EC8];
    Icon icons[32];
    u8 field71AC[0x7348 - 0x71AC];
    void* ledger;
    DayReport daily;
    SummaryReport summary;
    void* audio;
    s32 field7984;
    Record* records;
    s32 count;
    s32 page;
    Category category;
    s32 lastYear;
    s32 lastSeason;
    s32 lastDay;
    s32 year;
    s32 season;
    s32 day;
};
} // namespace Register

using namespace Register;
extern "C" {
extern void* gMessageBank;
extern Agc registerIconGraphics;
void ShowClippedLabel(Cursor*);
void HideClippedLabel(Cursor*);
void SetClippedLabelItem(Cursor*, s32);
void FormatMenuTransactionCaption(Cursor*);
void SetMenuCaptionName(Cursor*, Text*);
void SetMenuCaptionAmount(Cursor*, s32);
void ApplyMenuCaptionName(Cursor*);
void ClearMenuIcon(Icon*);
void SetMenuIconGraphics(Icon*, Agc*, u16, u16, u8);
void SetMenuIconItem(Icon*, s32);
void SetMenuIconQuantity(Icon*, s32);
const u8* GetMessageText(void*, u32, u32);
Text* AssignTemporaryTextMessage(Text*, const u8*);
s32 GetAnimalPurchasePrice(s32);
s32 GetAnimalOrderSalePrice(s32);
s32 GetBreedingOrderPrice(s32);
s32 GetFacilityPurchasePrice(s32);
const IconData* GetAnimalCatalogEntry(s32);
const IconData* GetBreedingCatalogEntry();
const IconData* GetFacilityCatalogEntry(s32);
Text* GetOrderAnimalDisplayName(Text*, s32);
Text* FormatOrderAnimalNameBySex(Text*, const u8*, s32);
}

static inline void Hide(Menu* menu) {
    menu->cursor.visible = 0;
    HideClippedLabel(&menu->cursor);
}

static inline void Show(Menu* menu) {
    menu->cursor.visible = 1;
    ShowClippedLabel(&menu->cursor);
}

extern "C" void RefreshRegisterCursorDetails(Menu* menu) {
    void* messages = gMessageBank;
    Text name;
    u8 id = menu->selected->id;
    if (static_cast<s32>(menu->selected->type) != 1) {
        if (id <= 31) {
            Icon* icon = menu->selected->icon;
            Record* record = &menu->records[id + menu->page * 32];
            switch (record->type) {
            case Product: {
                menu->cursor.mode = 3;
                SetClippedLabelItem(&menu->cursor, icon->item);
                s32 amount = Field<u16>(&itemTable[icon->item].price, 0) * 5;
                SetMenuCaptionAmount(&menu->cursor, amount * icon->quantity);
                break;
            }
            case Purchase:
                menu->cursor.mode = 2;
                GetAnimalCatalogEntry(record->id);
                SetMenuCaptionName(&menu->cursor, GetOrderAnimalDisplayName(&name, record->id));
                SetMenuCaptionAmount(&menu->cursor, -GetAnimalPurchasePrice(record->id));
                ApplyMenuCaptionName(&menu->cursor);
                break;
            case Order:
                menu->cursor.mode = 2;
                SetMenuCaptionName(&menu->cursor, FormatOrderAnimalNameBySex(&name, record->name, record->id));
                if (record->waived) {
                    SetMenuCaptionAmount(&menu->cursor, 0);
                } else {
                    SetMenuCaptionAmount(&menu->cursor, -GetBreedingOrderPrice(record->id));
                }
                ApplyMenuCaptionName(&menu->cursor);
                break;
            case Supply: {
                menu->cursor.mode = 2;
                SetClippedLabelItem(&menu->cursor, icon->item);
                s32 amount = Field<u16>(&itemTable[icon->item].price, 0) * 10;
                SetMenuCaptionAmount(&menu->cursor, -(amount * icon->quantity));
                break;
            }
            case Upgrade: {
                menu->cursor.mode = 2;
                const IconData* data = GetFacilityCatalogEntry(record->id);
                AssignTemporaryTextMessage(&name, GetMessageText(messages, data->messageGroup, data->message));
                SetMenuCaptionName(&menu->cursor, &name);
                SetMenuCaptionAmount(&menu->cursor, -GetFacilityPurchasePrice(record->id));
                ApplyMenuCaptionName(&menu->cursor);
                break;
            }
            case Sale:
                menu->cursor.mode = 2;
                SetMenuCaptionName(&menu->cursor, FormatOrderAnimalNameBySex(&name, record->name, record->id));
                SetMenuCaptionAmount(&menu->cursor, GetAnimalOrderSalePrice(record->id));
                ApplyMenuCaptionName(&menu->cursor);
                break;
            default:
                Hide(menu);
                return;
            }
            FormatMenuTransactionCaption(&menu->cursor);
            Show(menu);
            return;
        } else {
            Hide(menu);
        }
    } else {
        u16 label = menu->selected->label;
        if (label) {
            Text caption(GetMessageText(messages, 0x41, label));
            SetMenuCaptionName(&menu->cursor, &caption);
            ApplyMenuCaptionName(&menu->cursor);
            Show(menu);
        } else {
            Hide(menu);
        }
    }
}

static inline void SetIcon(Icon* icon, const IconData* data) {
    SetMenuIconGraphics(icon, &registerIconGraphics, data->root, data->group, data->frame);
    SetMenuIconQuantity(icon, 1);
}

extern "C" void RefreshRegisterPageIcons(Menu* menu) {
    for (s32 i = 0; i < 32; ++i) {
        s32 index = i + menu->page * 32;
        ClearMenuIcon(&menu->icons[i]);
        menu->icons[i].style.Set(8);
        switch (menu->records[index].type) {
        case Product:
            SetMenuIconItem(&menu->icons[i], menu->records[index].id);
            SetMenuIconQuantity(&menu->icons[i], menu->records[index].quantity);
            menu->icons[i].style.Set(6);
            break;
        case Purchase:
        case Sale:
            SetIcon(&menu->icons[i], GetAnimalCatalogEntry(menu->records[index].id));
            menu->icons[i].style.Set(7);
            break;
        case Order:
            SetIcon(&menu->icons[i], GetBreedingCatalogEntry());
            menu->icons[i].style.Set(7);
            break;
        case Supply:
            SetMenuIconItem(&menu->icons[i], menu->records[index].id);
            SetMenuIconQuantity(&menu->icons[i], menu->records[index].quantity);
            menu->icons[i].style.Set(7);
            break;
        case Upgrade:
            SetIcon(&menu->icons[i], GetFacilityCatalogEntry(menu->records[index].id));
            menu->icons[i].style.Set(7);
            break;
        }
    }
}

extern const Vec unitScaleVector;
extern u8 consoleAgcNodeVtable[];
extern u8 consoleStorageElementVtable[];
extern u8 __vt__8AgcFrame[];
extern Agc registerGraphics;
void SelectFrame_Wlp1_1BFD0(AgcFrameSlot*, u32);

// The local register resource uses the AgcFrame layout with module-specific
// base tables during construction and destruction.
struct RegisterFrame {
    void* table;
    Agc* resource;
    Vec position;
    Vec rotation;
    Vec scale;
    s16 alpha[4];
    AgcFrameData* frame;

    RegisterFrame()
        : table(consoleAgcNodeVtable), resource(&registerGraphics), position(origin), scale(unitScaleVector) {
        Vec angles = {0.0f, 0.0f, 0.0f};
        rotation = angles;
        reinterpret_cast<AgcNode*>(this)->ResetAlpha();
        table = consoleStorageElementVtable;
        frame = NULL;
        table = __vt__8AgcFrame;
    }

    ~RegisterFrame() {
        table = __vt__8AgcFrame;
        table = consoleStorageElementVtable;
        table = consoleAgcNodeVtable;
    }

    void Position(u32 index, Point& point) {
        SelectFrame_Wlp1_1BFD0(reinterpret_cast<AgcFrameSlot*>(this), index);
        point.x = frame->x;
        point.y = frame->y;
    }
};

typedef Method1<4, 8, void, Point*> SetPosition;
typedef Method1<4, 0x10, void, f32> SetDepth;

extern "C" {
void SetNumberPickerRange(void*, s32, s32, s32);
void SetSpinnerOptions(void*, void*, s32);
void* SetSpinnerSelection(void*, s32);
void* GetMenuYearLabels();
s32 PlaySoundEffect(void*, s32, s32);

void OpenRegisterDatePicker(Menu* menu) {
    RegisterFrame frame;
    Point position;
    switch (menu->category) {
    case Overall:
        break;
    case Daily:
        if (menu->selected->id == 33) {
            if (menu->lastDay > 0) {
                SetNumberPickerRange(menu->number, menu->lastDay + 1, 1, menu->day + 1);
                menu->number[0x534] = 1;
            } else {
                PlaySoundEffect(menu->audio, 2, 0);
                return;
            }
        }
        break;
    case Seasonal:
        // Only the year and season buttons have this callback.
        if (menu->selected->id == 32) {
            if (menu->lastYear > 0) {
                SetSpinnerOptions(menu->list, GetMenuYearLabels(), menu->lastYear + 1);
                SetSpinnerSelection(menu->list, menu->year);
                frame.Position(9, position);
            } else {
                PlaySoundEffect(menu->audio, 2, 0);
                return;
            }
        } else if (menu->selected->id == 33) {
            s32 count;
            if (menu->year == menu->lastYear) {
                if (menu->lastSeason > 0) {
                    count = menu->lastSeason + 1;
                } else {
                    PlaySoundEffect(menu->audio, 2, 0);
                    return;
                }
            } else {
                count = 4;
            }
            SetSpinnerOptions(menu->list, menu->seasons, count);
            SetSpinnerSelection(menu->list, menu->season);
            frame.Position(10, position);
        }
        reinterpret_cast<SetPosition*>(menu->list)->Invoke(&position);
        reinterpret_cast<SetDepth*>(menu->list)->Invoke(800.0f);
        if (Field<void*>(menu->list, 0x18)) {
            menu->list[0x1B8] = 1;
        }
        break;
    }
}

void ReadLedgerDay(void*, DayReport*, s32);
void ReadLedgerSeason(void*, SummaryReport*, s32, s32);
void ReadLedgerToDate(void*, SummaryReport*);
s16 CountFarmOrderEntries(DayData*);
s16 CountBulkOrderEntries(SummaryData*);
const u8* GetBulkPurchaseId(SummaryData*, u16);
const AnimalOrder* GetBulkAnimalOrder(SummaryData*, u16);
s16 GetBulkOrderSupplyQuantity(SummaryData*, u16);
const AnimalSale* GetBulkAnimalSale(SummaryData*, u16);
u8 HasAnimalSupplyOrders(DayData*);
s16 GetOrderedSupplyQuantity(DayData*, u16);
}

extern "C" void BuildRegisterRecords(Menu* menu, s32 year, s32 season, s32 day) {
    Record* record;
    Stock* stock;
    DayData* daily;
    SummaryData* summary;
    s32 item;
    s32 quantity;

    if (menu->records != NULL) {
        delete[] menu->records;
        menu->records = NULL;
        menu->count = 0;
    }

    // Retail adds one full page and the remainder to the entry count.
    switch (menu->category) {
    case Daily:
        ReadLedgerDay(menu->ledger, &menu->daily, day);
        stock = &menu->daily.stock;
        daily = &menu->daily.extra;
        menu->count = stock->CountItems();
        menu->count += CountFarmOrderEntries(daily);
        menu->count += menu->count % 32 + 32;
        break;
    case Seasonal:
        ReadLedgerSeason(menu->ledger, &menu->summary, year, season);
        stock = &menu->summary.stock;
        summary = &menu->summary.extra;
        menu->count = stock->CountItems();
        menu->count += CountBulkOrderEntries(summary);
        menu->count += menu->count % 32 + 32;
        break;
    case Overall:
        ReadLedgerToDate(menu->ledger, &menu->summary);
        stock = &menu->summary.stock;
        summary = &menu->summary.extra;
        menu->count = stock->CountItems();
        menu->count += CountBulkOrderEntries(summary);
        menu->count += menu->count % 32 + 32;
        break;
    }
    s32 index;
    menu->records = new ("ConsoleRegister.cpp", 1259) Record[menu->count];
    for (index = 0; index < menu->count; ++index) {
        menu->records[index].Clear();
    }
    record = menu->records;
    for (index = 0; index < Stock::Count; ++index) {
        stock->Read(&item, &quantity, index);
        if (item != NoItem && quantity > 0) {
            record->id = item;
            record->quantity = quantity;
            record->type = Product;
            ++record;
        }
    }
    switch (menu->category) {
    case Seasonal:
    case Overall:
        for (index = 0; index < summary->purchaseCount; ++index) {
            record->id = *GetBulkPurchaseId(summary, index);
            record->type = Purchase;
            ++record;
        }
        for (index = 0; index < summary->orderCount; ++index) {
            record->id = GetBulkAnimalOrder(summary, index)->id;
            record->SetName(GetBulkAnimalOrder(summary, index)->name);
            if (GetBulkAnimalOrder(summary, index)->status != -1) {
                record->waived = 1;
            } else {
                record->waived = 0;
            }
            record->type = Order;
            ++record;
        }
        for (index = 0; index < 3; ++index) {
            quantity = GetBulkOrderSupplyQuantity(summary, index);
            if (quantity > 0) {
                record->id = AnimalSupplyId(index);
                record->quantity = quantity;
                record->type = Supply;
                ++record;
            }
        }
        for (index = 0; index < 8; ++index) {
            if ((1 << index) & summary->tools) {
                record->id = FarmToolId(index);
                record->quantity = 1;
                record->type = Supply;
                ++record;
            }
        }
        for (index = 0; index < 4; ++index) {
            if ((1 << index) & summary->upgrades) {
                record->id = index;
                record->type = Upgrade;
                ++record;
            }
        }
        for (index = 0; index < summary->saleCount; ++index) {
            record->id = GetBulkAnimalSale(summary, index)->id;
            record->SetName(GetBulkAnimalSale(summary, index)->name);
            record->type = Sale;
            ++record;
        }
        break;
    case Daily:
        if (daily->purchase != 31) {
            record->id = daily->purchase;
            record->type = Purchase;
            ++record;
        }
        if (daily->order.slot != -1) {
            record->id = daily->order.id;
            record->SetName(daily->order.name);
            if (daily->order.status != -1) {
                record->waived = 1;
            } else {
                record->waived = 0;
            }
            record->type = Order;
            ++record;
        }
        if (HasAnimalSupplyOrders(daily)) {
            for (index = 0; index < 3; ++index) {
                quantity = GetOrderedSupplyQuantity(daily, index);
                if (quantity > 0) {
                    record->id = AnimalSupplyId(index);
                    record->quantity = quantity;
                    record->type = Supply;
                    ++record;
                }
            }
        }
        if (daily->tools) {
            for (index = 0; index < 8; ++index) {
                if ((1 << index) & daily->tools) {
                    record->id = FarmToolId(index);
                    record->quantity = 1;
                    record->type = Supply;
                    ++record;
                }
            }
        }
        if (daily->upgrades) {
            for (index = 0; index < 4; ++index) {
                if ((1 << index) & daily->upgrades) {
                    record->id = index;
                    record->type = Upgrade;
                    ++record;
                }
            }
        }
        if (daily->sale.slot != -1 && static_cast<s32>(daily->sale.id) != 31) {
            record->id = daily->sale.id;
            record->SetName(daily->sale.name);
            record->type = Sale;
        }
        break;
    }
}
#endif
