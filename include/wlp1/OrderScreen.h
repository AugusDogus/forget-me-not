#ifndef WLP1_ORDER_SCREEN_H
#define WLP1_ORDER_SCREEN_H

#include "game/OrderList.h"
#include "game/Virtual.h"

#ifdef AWL_HOST
#include "game/ConsoleMenu.h"
#include "game/ListMenu.h"
#include "game/Money.h"
#include "game/NumberPicker.h"
#include "wlp1/OrderPrices.h"

struct AnimalRecord;
typedef MenuTextBuffer OrderText;

namespace OrderChoices {
struct OrderMenu;
typedef Point OrderPoint;
typedef ConsoleElement OrderWidget;
typedef NamedLabel OrderCursor;
typedef ::OrderSelection OrderSelection;
typedef AnimalRecord OrderAnimal;
typedef Money OrderBalance;
typedef ListMenu OrderChoiceList;
typedef NumberPicker OrderQuantity;
#else
struct OrderText {
    OrderText();
    explicit OrderText(const u8* text);
    virtual ~OrderText();
    u8* Data() const;
    void Reserve(u32 size);
    void Assign(const u8* message);
    u32 capacity;
    u8* data;
};

namespace OrderChoices {
struct OrderMenu;

struct OrderPoint {
    f32 x, y;
};

struct OrderWidget : VirtualPrefix<4> {
    virtual void SetPosition(const OrderPoint&);
    virtual void GetPosition(OrderPoint&) const;
};

struct OrderCursor : OrderWidget {
    u8 field08[0x255 - 8];
    bool visible;
    u8 field256[0x284 - 0x256];
};

#endif

struct OrderButton {
    typedef void (*Action)(OrderMenu*, OrderButton*);

    u8 id;
    OrderWidget* icon;
    u8 up, down, left, right;
    Action confirm, cancel, buttonX, buttonY, buttonZ;
    Action previousPage, nextPage;
    void (*scroll)(OrderMenu*, s32, OrderButton*);
    void (*focus)(OrderMenu*, OrderWidget*, bool);
    u8 type;
    u16 label;
    u16 help;
};

#ifndef AWL_HOST
struct OrderPrompt : VirtualSlots<0, 0xC> {
    virtual void Show(s32 id, s32 first, s32 second) = 0;
    virtual void Clear() = 0;
};

struct OrderSelection : virtual OrderList {
    virtual ~OrderSelection();
    virtual void Clear();
    virtual void Serialize(void*);

    struct Slot {
        s32 item;
        s16 quantity;
    };

    Slot slots[3];
};

struct OrderAnimal {
    s32 kind;
    s32 variant;
    s32 id;
};

struct OrderBalance {
    u8 field00[4];
    s32 current, maximum, minimum;
    u8 field10[0x1C - 0x10];
};

struct OrderChoiceList {
    u8 field00[0x2C8];
    OrderText* labels;
    OrderText* prices;
    s32 count, selected;
    u8 open;
    bool hasLabels, hasPrices, showMarker, showFrame;
    u8 field2DD[0x334 - 0x2DD];
};

struct OrderQuantity {
    u8 field00[0x524];
    s32 current, maximum, minimum, digits;
    u8 enabled;
    bool centered, showIcon;
    u8 field537[0x570 - 0x537];
};

#endif

enum OrderKind {
    AnimalCategories = 0,
    CattlePurchase = 1,
    SheepPurchase = 2,
    ChickenPurchase = 3,
    BreedingMethod = 4,
    PaidBreeding = 5,
    PairedBreeding = 6,
    ChoosePartner = 7,
    ItemCategories = 8,
    FarmTools = 9,
    AnimalSupplies = 10,
    Facilities = 11,
    SaleCategories = 12,
    CattleSale = 13,
    ChickenSale = 14,
    SheepSale = 15,
    DuckSale = 16,
    ChooseQuantity = 17,
    ReviewPurchase = 18,
    ReviewBreeding = 19,
    ReviewItem = 20,
    ReviewFacility = 21,
    ReviewSale = 22,
    ConfirmOrder = 23,
    Closed = 26
};

struct OrderDefinition {
    u8 next[8];
    s32 message;
};

// Each page fills in its own options and count. The preceding page supplies the message.
struct OrderStep {
    s8 options[8];
    s32 message;
    u16 kind;
    u8 count;
    u8 selection;

#ifndef __MWERKS__
    OrderStep() : options(), message(0), kind(0), count(0), selection(0) {}
#endif

    bool Stop() {
        kind = Closed;
        return true;
    }

    void Open(u16 page) {
        kind = page;
        selection = 0;
    }
};

struct OrderTransition {
    s32 scene, mode, field08;
    s32 timer, field10, field14;
};

#ifdef AWL_HOST
struct OrderMenu : Task, virtual MenuDialog {
    OrderMenu();
    virtual ~OrderMenu();
    virtual s32 BeginUpdate(u32);
    virtual s32 Draw(u32) { return 0; }
    virtual void OnStart(const MenuRequest&);
    virtual void OnFinish(const s32&);

    OrderButton* Find(u8 id) {
        for (u32 i = 0; i < entryCount; ++i) {
            if (entries[i].id == id) return &entries[i];
        }
        return NULL;
    }

#else
extern "C" {
void CloseListMenu(OrderChoiceList*);
void OpenListMenu(OrderChoiceList*);
void SetListMenuEntries(OrderChoiceList*, ::OrderText*, ::OrderText*, s32);
void SetListMenuOffset(OrderChoiceList*, f32, f32);
}

struct OrderMenu {
    u8 prefix[0x4C];
    OrderPrompt* prompt;
#endif
    OrderButton buttons[8];
    OrderButton* entries;
    u32 entryCount;
    OrderButton* selected;
    OrderSelection active;
    OrderSelection pending;
    OrderBalance balance;
    OrderBalance initialBalance;
#ifdef AWL_HOST
    ConsoleItem background, first, second;
    ItemPriceSlot itemSlot;
    NamedPriceSlot named;
    ModelPriceSlot models[3];
    ProductPriceSlot product;
    AlternatePriceSlot alternate;
    NamedLabel cursor;
    MoneyCounter moneyCounter;
#else
    u8 field324[0x3924 - 0x324];
    OrderCursor cursor;
    u8 moneyCounter[0x3CF8 - 0x3BA8];
#endif
    OrderChoiceList choices;
    OrderQuantity quantity;
    s32 mode;
    s32 state;
    OrderDefinition page;
    ::OrderText labels[8];
    ::OrderText prices[8];
    OrderStep steps[16];
    u16 tools[8];
    s32 depth;
    s32 confirmed;
    s32 previous;
    s32 item;
    s32 amount;
    OrderTransition next;
    u8 finished;

    bool CloseChoices(OrderStep* step) {
        CloseListMenu(&choices);
        return step->Stop();
    }

    s32 CurrentItem() const { return item; }

    void ShowList(s32 count, ::OrderText* values) {
#ifdef AWL_HOST
        if (choices.active) {
#else
        if (choices.open == 1) {
#endif
            CloseListMenu(&choices);
        }
        SetListMenuEntries(&choices, labels, values, count);
        SetListMenuOffset(&choices, 0.0f, -32.0f);
        OpenListMenu(&choices);
    }
};

extern "C" {
#ifdef AWL_HOST
extern OrderButton orderButtons[8];
extern void* gMessageBank;
const u8* GetMessageText(void*, u32, u32);
MenuTextBuffer* GetOrderAnimalDisplayName(MenuTextBuffer*, s32);
void InitializeOrderMenuWidgets(OrderMenu*);
void RegisterOrderMenuWidgets(OrderMenu*);
void InitializeOrderMenuBalance(OrderMenu*);
void RefreshOrderMenuSlots(OrderMenu*);
void RefreshOrderMenuBalance(OrderMenu*);
void RefreshOrderSlotsAndBalance(OrderMenu*);
void RefreshOrderMenuCaption(OrderMenu*);
void SelectOrderMenuButton(OrderMenu*, u32);
void HandleOrderMenuNavigation(OrderMenu*, u32, u32);
s32 CalculateOrderBalanceDelta(OrderMenu*);
void HandleOrderMenuChoice(OrderMenu*, s32);
#else
extern u8* gSaveGame;
extern void* gMessageBank;
const u8* GetMessageText(void*, u8, u32);
const u8* GetSavedName(void*, s32);
void GetOrderAnimalDisplayName(::OrderText*, s32);
#endif
s32 ResolveSavedNameIndex(s32);
s32 GetAnimalPurchasePrice(s32);
#ifdef AWL_HOST
s32 ShowClippedLabel(ClippedLabel*);
void HideClippedLabel(ClippedLabel*);
#else
s32 ShowClippedLabel(OrderCursor*);
void HideClippedLabel(OrderCursor*);
#endif
void ApplyMenuCaptionName(OrderCursor*);

extern OrderDefinition orderPages[24];
extern const s32 lbl_2_rodata_12CC[8];
u32 GetNumberPickerValue(const OrderQuantity*);
s32 PopOrderMenuStep(OrderMenu*);
void AdvanceOrderMenuStep(OrderMenu*);
bool DispatchOrderMenuStep(OrderMenu*, OrderStep*);
void AcceptSupplyOrderQuantity(OrderMenu*);
void CancelSupplyOrderQuantity(OrderMenu*);
s32 CountUnownedOrderTools();
void PrepareAnimalPurchaseOrder(OrderMenu*, OrderSelection*);
void PrepareFacilityOrder(OrderMenu*, OrderSelection*);
void ShowAnimalOrderCategories(OrderMenu*, OrderStep*);
void ShowCattlePurchaseOptions(OrderMenu*, OrderStep*);
void ShowSheepPurchaseOption(OrderMenu*, OrderStep*);
void ShowChickenPurchaseOptions(OrderMenu*, OrderStep*);
void ShowBreedingMethodChoices(OrderMenu*, OrderStep*);
void ShowCowsWithBreedingFees(OrderMenu*, OrderStep*);
void ShowCowsForPairedBreeding(OrderMenu*, OrderStep*);
void ShowBreedingPartnerBulls(OrderMenu*, OrderStep*);
void ShowOrderItemCategories(OrderMenu*, OrderStep*);
void ShowFarmToolOrderList(OrderMenu*, OrderStep*);
void ShowAnimalSupplyOrderList(OrderMenu*, OrderStep*);
void ShowFacilityOrderList(OrderMenu*, OrderStep*);
void ShowAnimalSaleCategories(OrderMenu*, OrderStep*);
void ShowCattleSaleList(OrderMenu*, OrderStep*);
void ShowSheepSaleList(OrderMenu*, OrderStep*);
void ShowChickenSaleList(OrderMenu*, OrderStep*);
void ShowDuckSaleList(OrderMenu*, OrderStep*);
void OpenSupplyOrderQuantityPicker(OrderMenu*, OrderStep*);
void ShowBreedingAnimalList(OrderMenu*, OrderStep*, bool female, bool showKind);
void ShowPoultrySaleList(OrderMenu*, OrderStep*, s32 kind);
}

} // namespace OrderChoices

#endif
