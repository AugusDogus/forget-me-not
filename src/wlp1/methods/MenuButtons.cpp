#include "dolphin/types.h"
#ifdef AWL_HOST
#include "game/RucksackNavigation.h"
#include "wlp1/StorageWindow.h"
#include "wlp1/ShopMenu.h"
#include "wlp1/OrderScreen.h"
#include "wlp1/StallMenu.h"
#include "wlp1/ToolShelf.h"
struct NameEntry;
#endif

namespace ConsoleInput {
struct Menu;
struct Widget;
struct Button;

typedef void Action(Menu*, Button*);
typedef void Scroll(Menu*, s32 direction, Button*);
typedef void Focus(Menu*, Widget*, bool focused);

struct Button {
    u8 id;
    Widget* widget;
    struct Neighbors {
        u8 up, down, left, right;
    } links;
    struct Handlers {
        Action* confirm;
        Action* cancel;
        Action* x;
        Action* y;
        Action* z;
        Action* previousPage;
        Action* nextPage;
        Scroll* scroll;
        Focus* focus;
    } handlers;
    u8 messageType;
    u16 label;
    u16 help;
};

// Each screen copies its table before attaching the live widgets. The empty
// callbacks are local to each screen's original translation unit.
extern "C" {
Action IgnoreButton;
Scroll IgnoreScroll;
Focus IgnoreFocus;

#ifdef AWL_HOST
typedef void StorageAction(StorageWindow*, StorageButton*);
StorageAction ForwardStorageConfirm, ForwardStorageCancel, ForwardStorageInspect;
StorageAction ForwardStoragePreviousPage, ForwardStorageNextPage;
StorageAction SwitchStorageTab, OpenSelectedStoragePage;
void ForwardStorageTabScroll(StorageWindow*, s32, StorageButton*);
void ForwardStorageFocus(StorageWindow*, ConsoleElement*, bool);
static void IgnoreStorageButton(StorageWindow*, StorageButton*) {}
static void IgnoreStorageFocus(StorageWindow*, ConsoleElement*, bool) {}

#define STORAGE_LINKS(up, down, left, right) up, down, left, right
#define STORAGE_SLOT                                                                               \
    ForwardStorageConfirm, ForwardStorageCancel, IgnoreStorageButton, ForwardStorageInspect,        \
        IgnoreStorageButton, ForwardStoragePreviousPage, ForwardStorageNextPage,                    \
        ForwardStorageTabScroll, ForwardStorageFocus
#define STORAGE_COMMAND(confirm)                                                                   \
    confirm, ForwardStorageCancel, IgnoreStorageButton, ForwardStorageInspect, IgnoreStorageButton,  \
        IgnoreStorageButton, IgnoreStorageButton, ForwardStorageTabScroll, IgnoreStorageFocus
#define STORAGE_HAND STORAGE_COMMAND(ForwardStorageConfirm)

extern const StorageButton storageButtons[] = {
#else
#define STORAGE_LINKS(up, down, left, right) {up, down, left, right}
#define STORAGE_HAND STORAGE_COMMAND(StorageConfirm)
Action StorageConfirm, StorageCancel, StorageY, StoragePrevious, StorageNext;
Action SwitchStorageTab, OpenSelectedStoragePage;
Scroll StorageScroll;
Focus StorageFocus;

#define STORAGE_SLOT                                                                               \
    {StorageConfirm, StorageCancel, IgnoreButton, StorageY, IgnoreButton, StoragePrevious,           \
     StorageNext, StorageScroll, StorageFocus}
#define STORAGE_COMMAND(confirm)                                                                   \
    {confirm, StorageCancel, IgnoreButton, StorageY, IgnoreButton, IgnoreButton, IgnoreButton,        \
     StorageScroll, IgnoreFocus}

extern const Button storageButtons[] = {
#endif
    {0, NULL, STORAGE_LINKS(15, 5, 20, 1), STORAGE_SLOT},
    {1, NULL, STORAGE_LINKS(16, 6, 0, 2), STORAGE_SLOT},
    {2, NULL, STORAGE_LINKS(17, 7, 1, 3), STORAGE_SLOT},
    {3, NULL, STORAGE_LINKS(18, 8, 2, 4), STORAGE_SLOT},
    {4, NULL, STORAGE_LINKS(19, 9, 3, 5), STORAGE_SLOT},
    {5, NULL, STORAGE_LINKS(0, 10, 20, 6), STORAGE_SLOT},
    {6, NULL, STORAGE_LINKS(1, 11, 5, 7), STORAGE_SLOT},
    {7, NULL, STORAGE_LINKS(2, 12, 6, 8), STORAGE_SLOT},
    {8, NULL, STORAGE_LINKS(3, 13, 7, 9), STORAGE_SLOT},
    {9, NULL, STORAGE_LINKS(4, 21, 8, 9), STORAGE_SLOT},

    {10, NULL, STORAGE_LINKS(5, 15, 23, 11), STORAGE_SLOT},
    {11, NULL, STORAGE_LINKS(6, 16, 10, 12), STORAGE_SLOT},
    {12, NULL, STORAGE_LINKS(7, 17, 11, 13), STORAGE_SLOT},
    {13, NULL, STORAGE_LINKS(8, 18, 12, 14), STORAGE_SLOT},
    {14, NULL, STORAGE_LINKS(21, 19, 13, 15), STORAGE_SLOT},
    {15, NULL, STORAGE_LINKS(10, 0, 24, 16), STORAGE_SLOT},
    {16, NULL, STORAGE_LINKS(11, 1, 15, 17), STORAGE_SLOT},
    {17, NULL, STORAGE_LINKS(12, 2, 16, 18), STORAGE_SLOT},
    {18, NULL, STORAGE_LINKS(13, 3, 17, 19), STORAGE_SLOT},
    {19, NULL, STORAGE_LINKS(14, 4, 18, 19), STORAGE_SLOT},

    {20, NULL, STORAGE_LINKS(24, 23, 5, 0), STORAGE_HAND},
    {21, NULL, STORAGE_LINKS(9, 14, 22, 22), STORAGE_COMMAND(SwitchStorageTab), 1, 1, 1},
    {22, NULL, STORAGE_LINKS(9, 15, 21, 21), STORAGE_COMMAND(SwitchStorageTab), 1, 1, 1},
    {23, NULL, STORAGE_LINKS(20, 24, 15, 10), STORAGE_COMMAND(OpenSelectedStoragePage), 1, 1, 1},
    {24, NULL, STORAGE_LINKS(23, 20, 19, 15), STORAGE_COMMAND(OpenSelectedStoragePage), 1, 1, 1},
};

#undef STORAGE_LINKS
#undef STORAGE_HAND
#undef STORAGE_COMMAND
#undef STORAGE_SLOT

#ifdef AWL_HOST
void OnRegisterTabButton(ShopMenu*);
void OnRegisterTabScroll(ShopMenu*, s32);
void OnRegisterCellFocus(ShopMenu*, ConsoleElement*, bool);
void OnRegisterDateButton(ShopMenu*);
void OnRegisterPreviousPageButton(ShopMenu*);
void OnRegisterNextPageButton(ShopMenu*);
void OnRegisterCropShipmentButton(ShopMenu*);
void OnRegisterDairyShipmentButton(ShopMenu*);
void OnRegisterOrderButton(ShopMenu*);
void OnRegisterHelpButton(ShopMenu*);
static void SkipShopAction(ShopMenu*) {}
static void SkipShopFocus(ShopMenu*, ConsoleElement*, bool) {}
static void SkipShopScroll(ShopMenu*, s32) {}

#define INVENTORY_LINKS(up, down, left, right) up, down, left, right
#define INVENTORY_CELL                                                                             \
    SkipShopAction, SkipShopAction, SkipShopAction, SkipShopAction, SkipShopAction,                 \
        OnRegisterPreviousPageButton, OnRegisterNextPageButton, OnRegisterTabScroll, OnRegisterCellFocus
#define INVENTORY_COMMAND(confirm, scroll)                                                         \
    confirm, SkipShopAction, SkipShopAction, OnRegisterHelpButton, SkipShopAction,                  \
        SkipShopAction, SkipShopAction, scroll, SkipShopFocus
#define ChangeInventoryTab OnRegisterTabScroll
#define SelectInventoryTab OnRegisterTabButton
#define IgnoreButton SkipShopAction
#define IgnoreScroll SkipShopScroll
#else
#define INVENTORY_LINKS(up, down, left, right) {up, down, left, right}
Action InventoryPrevious, InventoryNext, InventoryHelp, SelectInventoryTab;
Action OnRegisterDateButton, OnRegisterCropShipmentButton, OnRegisterDairyShipmentButton, OnRegisterOrderButton;
Scroll ChangeInventoryTab;
Focus InventoryFocus;

#define INVENTORY_CELL                                                                             \
    {IgnoreButton, IgnoreButton, IgnoreButton, IgnoreButton, IgnoreButton, InventoryPrevious,        \
     InventoryNext, ChangeInventoryTab, InventoryFocus}
#define INVENTORY_COMMAND(confirm, scroll)                                                         \
    {confirm, IgnoreButton, IgnoreButton, InventoryHelp, IgnoreButton, IgnoreButton, IgnoreButton,    \
     scroll, IgnoreFocus}

#endif

// The selector resolves this link to the current one of the three category tabs.
enum { CurrentTab = 44 };

#ifdef AWL_HOST
extern const ShopButton inventoryButtons[ShopMenu::ButtonCount] = {
#else
extern const Button inventoryButtons[] = {
#endif
    {0, NULL, INVENTORY_LINKS(CurrentTab, 8, 34, 1), INVENTORY_CELL},
    {1, NULL, INVENTORY_LINKS(CurrentTab, 9, 0, 2), INVENTORY_CELL},
    {2, NULL, INVENTORY_LINKS(CurrentTab, 10, 1, 3), INVENTORY_CELL},
    {3, NULL, INVENTORY_LINKS(CurrentTab, 11, 2, 4), INVENTORY_CELL},
    {4, NULL, INVENTORY_LINKS(CurrentTab, 12, 3, 5), INVENTORY_CELL},
    {5, NULL, INVENTORY_LINKS(CurrentTab, 13, 4, 6), INVENTORY_CELL},
    {6, NULL, INVENTORY_LINKS(CurrentTab, 14, 5, 7), INVENTORY_CELL},
    {7, NULL, INVENTORY_LINKS(CurrentTab, 15, 6, 34), INVENTORY_CELL},

    {8, NULL, INVENTORY_LINKS(0, 16, 35, 9), INVENTORY_CELL},
    {9, NULL, INVENTORY_LINKS(1, 17, 8, 10), INVENTORY_CELL},
    {10, NULL, INVENTORY_LINKS(2, 18, 9, 11), INVENTORY_CELL},
    {11, NULL, INVENTORY_LINKS(3, 19, 10, 12), INVENTORY_CELL},
    {12, NULL, INVENTORY_LINKS(4, 20, 11, 13), INVENTORY_CELL},
    {13, NULL, INVENTORY_LINKS(5, 21, 12, 14), INVENTORY_CELL},
    {14, NULL, INVENTORY_LINKS(6, 22, 13, 15), INVENTORY_CELL},
    {15, NULL, INVENTORY_LINKS(7, 23, 14, 35), INVENTORY_CELL},

    {16, NULL, INVENTORY_LINKS(8, 24, 36, 17), INVENTORY_CELL},
    {17, NULL, INVENTORY_LINKS(9, 25, 16, 18), INVENTORY_CELL},
    {18, NULL, INVENTORY_LINKS(10, 26, 17, 19), INVENTORY_CELL},
    {19, NULL, INVENTORY_LINKS(11, 27, 18, 20), INVENTORY_CELL},
    {20, NULL, INVENTORY_LINKS(12, 28, 19, 21), INVENTORY_CELL},
    {21, NULL, INVENTORY_LINKS(13, 29, 20, 22), INVENTORY_CELL},
    {22, NULL, INVENTORY_LINKS(14, 30, 21, 23), INVENTORY_CELL},
    {23, NULL, INVENTORY_LINKS(15, 31, 22, 36), INVENTORY_CELL},

    {24, NULL, INVENTORY_LINKS(16, 40, 36, 25), INVENTORY_CELL},
    {25, NULL, INVENTORY_LINKS(17, 40, 24, 26), INVENTORY_CELL},
    {26, NULL, INVENTORY_LINKS(18, 40, 25, 27), INVENTORY_CELL},
    {27, NULL, INVENTORY_LINKS(19, 40, 26, 28), INVENTORY_CELL},
    {28, NULL, INVENTORY_LINKS(20, 40, 27, 29), INVENTORY_CELL},
    {29, NULL, INVENTORY_LINKS(21, 40, 28, 30), INVENTORY_CELL},
    {30, NULL, INVENTORY_LINKS(22, 40, 29, 31), INVENTORY_CELL},
    {31, NULL, INVENTORY_LINKS(23, 40, 30, 36), INVENTORY_CELL},

    {32, NULL, INVENTORY_LINKS(36, 33, 40, 40), INVENTORY_COMMAND(OnRegisterDateButton, IgnoreScroll), 1, 306, 208},
    {33, NULL, INVENTORY_LINKS(32, 34, 41, 41), INVENTORY_COMMAND(OnRegisterDateButton, IgnoreScroll), 1, 307, 209},
    {34, NULL, INVENTORY_LINKS(33, 35, 7, 0), INVENTORY_COMMAND(OnRegisterCropShipmentButton, ChangeInventoryTab), 1, 308, 210},
    {35, NULL, INVENTORY_LINKS(34, 36, 15, 8), INVENTORY_COMMAND(OnRegisterDairyShipmentButton, ChangeInventoryTab), 1, 309, 211},
    {36, NULL, INVENTORY_LINKS(35, 32, 31, 24), INVENTORY_COMMAND(OnRegisterOrderButton, ChangeInventoryTab), 1, 310, 212},
    {37, NULL, INVENTORY_LINKS(33, 0, 39, 38), INVENTORY_COMMAND(SelectInventoryTab, ChangeInventoryTab), 1, 311, 213},
    {38, NULL, INVENTORY_LINKS(42, 2, 37, 39), INVENTORY_COMMAND(SelectInventoryTab, ChangeInventoryTab), 1, 312, 214},
    {39, NULL, INVENTORY_LINKS(42, 5, 38, 37), INVENTORY_COMMAND(SelectInventoryTab, ChangeInventoryTab), 1, 313, 215},
    {40, NULL, INVENTORY_LINKS(24, 41, 33, 33), INVENTORY_COMMAND(IgnoreButton, ChangeInventoryTab), 1, 314, 216},
    {41, NULL, INVENTORY_LINKS(40, 42, 33, 33), INVENTORY_COMMAND(IgnoreButton, ChangeInventoryTab), 1, 315, 217},
    {42, NULL, INVENTORY_LINKS(41, CurrentTab, 33, 33), INVENTORY_COMMAND(IgnoreButton, ChangeInventoryTab), 1, 316, 218},
};

#ifdef AWL_HOST
#undef ChangeInventoryTab
#undef SelectInventoryTab
#undef IgnoreButton
#undef IgnoreScroll
#endif
#undef INVENTORY_LINKS
#undef INVENTORY_COMMAND
#undef INVENTORY_CELL

#ifdef AWL_HOST
void RequestNameEntryConfirmation(NameEntry*);
void AppendNameEntryCharacter(NameEntry*);
void DeleteNameEntryCharacter(NameEntry*);
void HandleNameEntryScroll(NameEntry*, s32);

// The recovered menu handlers take fewer arguments than the button callbacks.
static void AcceptName(void* self, RucksackButton*) {
    RequestNameEntryConfirmation(static_cast<NameEntry*>(self));
}
static void EnterCharacter(void* self, RucksackButton*) {
    AppendNameEntryCharacter(static_cast<NameEntry*>(self));
}
static void DeleteCharacter(void* self, RucksackButton*) {
    DeleteNameEntryCharacter(static_cast<NameEntry*>(self));
}
static void ScrollNameEntry(void* self, s32 action, RucksackButton*) {
    HandleNameEntryScroll(static_cast<NameEntry*>(self), action);
}

#define NAME_ACTIONS(confirm, cancel)                                                              \
    confirm, cancel, IgnoreRucksackAction, IgnoreRucksackAction, IgnoreRucksackAction,             \
        IgnoreRucksackAction, IgnoreRucksackAction, ScrollNameEntry, IgnoreRucksackFocus

RucksackButton nameButtons[] = {
    {0, NULL, 0, 0, 0, 0, NAME_ACTIONS(IgnoreRucksackAction, IgnoreRucksackAction)},
    {1, NULL, 2, 2, 1, 1, NAME_ACTIONS(AcceptName, DeleteCharacter)},
    {2, NULL, 0, 0, 0, 0, NAME_ACTIONS(EnterCharacter, DeleteCharacter)},
};
#else
Action AcceptName, EnterCharacter, DeleteCharacter;
Scroll ScrollNameEntry;

#define NAME_ACTIONS(confirm, cancel)                                                              \
    {confirm, cancel, IgnoreButton, IgnoreButton, IgnoreButton, IgnoreButton, IgnoreButton,          \
     ScrollNameEntry, IgnoreFocus}

Button nameButtons[] = {
    {0, NULL, {0, 0, 0, 0}, NAME_ACTIONS(IgnoreButton, IgnoreButton)},
    {1, NULL, {2, 2, 1, 1}, NAME_ACTIONS(AcceptName, DeleteCharacter)},
    {2, NULL, {0, 0, 0, 0}, NAME_ACTIONS(EnterCharacter, DeleteCharacter)},
};
#endif

#undef NAME_ACTIONS

#ifdef AWL_HOST
using OrderChoices::OrderMenu;
using OrderChoices::OrderButton;
typedef void OrderAction(OrderMenu*, OrderButton*);
OrderAction OnAnimalOrderButton, OnItemOrderButton, OnUpgradeOrderButton, OnAnimalSaleButton;
OrderAction OnOrderSummaryButton, OnOrderReturnToRegister, OnOrderHelpButton;
static void SkipOrderAction(OrderMenu*, OrderButton*) {}
static void SkipOrderScroll(OrderMenu*, s32, OrderButton*) {}
static void SkipOrderFocus(OrderMenu*, ConsoleElement*, bool) {}

#define ORDER_LINKS(up, down, left, right) up, down, left, right
#define ORDER_ACTIONS(confirm)                                                                     \
    confirm, SkipOrderAction, SkipOrderAction, OnOrderHelpButton, SkipOrderAction,                  \
        SkipOrderAction, SkipOrderAction, SkipOrderScroll, SkipOrderFocus

OrderButton orderButtons[8] = {
#else
#define ORDER_LINKS(up, down, left, right) {up, down, left, right}
Action OnAnimalOrderButton, OnItemOrderButton, OnUpgradeOrderButton, OnAnimalSaleButton, OnOrderSummaryButton, OnOrderReturnToRegister;
Action OrderHelp;

#define ORDER_ACTIONS(confirm)                                                                     \
    {confirm, IgnoreButton, IgnoreButton, OrderHelp, IgnoreButton, IgnoreButton, IgnoreButton,       \
     IgnoreScroll, IgnoreFocus}

Button orderButtons[] = {
#endif
    {0, NULL, ORDER_LINKS(5, 1, 7, 7), ORDER_ACTIONS(OnAnimalOrderButton), 1, 317, 219},
    {1, NULL, ORDER_LINKS(0, 2, 7, 7), ORDER_ACTIONS(OnItemOrderButton), 1, 318, 220},
    {2, NULL, ORDER_LINKS(1, 3, 7, 7), ORDER_ACTIONS(OnItemOrderButton), 1, 319, 221},
    {3, NULL, ORDER_LINKS(2, 4, 6, 6), ORDER_ACTIONS(OnItemOrderButton), 1, 320, 222},
    {4, NULL, ORDER_LINKS(3, 5, 6, 6), ORDER_ACTIONS(OnUpgradeOrderButton), 1, 321, 223},
    {5, NULL, ORDER_LINKS(4, 0, 6, 6), ORDER_ACTIONS(OnAnimalSaleButton), 1, 322, 224},
    {6, NULL, ORDER_LINKS(7, 7, 3, 3), ORDER_ACTIONS(OnOrderReturnToRegister), 1, 323, 225},
    {7, NULL, ORDER_LINKS(6, 6, 2, 2), ORDER_ACTIONS(OnOrderSummaryButton), 1, 324, 226},
};

#undef ORDER_LINKS
#undef ORDER_ACTIONS

#ifdef AWL_HOST
void SelectSeed(SeedShelf*, ShelfSlot*);
static void IgnoreSeedButton(SeedShelf*, ShelfSlot*) {}
static void IgnoreSeedScroll(SeedShelf*, s32, ShelfSlot*) {}
static void IgnoreSeedFocus(SeedShelf*, ConsoleElement*, bool) {}
void SelectStall(BarnMenu*, BarnButton*);
#else
Action SelectSeed, SelectStall;
#endif

#define CONFIRM_ONLY(confirm)                                                                      \
    {confirm, IgnoreButton, IgnoreButton, IgnoreButton, IgnoreButton, IgnoreButton, IgnoreButton,    \
     IgnoreScroll, IgnoreFocus}

#ifdef AWL_HOST
#define SEED_SLOT(id, up, down, left, right)                                                       \
    {id, NULL, up, down, left, right, SelectSeed, IgnoreSeedButton, IgnoreSeedButton,                \
     IgnoreSeedButton, IgnoreSeedButton, IgnoreSeedButton, IgnoreSeedButton, IgnoreSeedScroll,       \
     IgnoreSeedFocus, 1, 338, 241}
ShelfSlot seedShelfButtons[] = {
#else
#define SEED_SLOT(id, up, down, left, right)                                                       \
    {id, NULL, {up, down, left, right}, CONFIRM_ONLY(SelectSeed), 1, 338, 241}
Button seedShelfButtons[] = {
#endif
    SEED_SLOT(0, 8, 4, 3, 1),
    SEED_SLOT(1, 9, 5, 0, 2),
    SEED_SLOT(2, 10, 6, 1, 3),
    SEED_SLOT(3, 11, 7, 2, 0),
    SEED_SLOT(4, 0, 8, 7, 5),
    SEED_SLOT(5, 1, 9, 4, 6),
    SEED_SLOT(6, 2, 10, 5, 7),
    SEED_SLOT(7, 3, 11, 6, 4),
    SEED_SLOT(8, 4, 0, 11, 9),
    SEED_SLOT(9, 5, 1, 8, 10),
    SEED_SLOT(10, 6, 2, 9, 11),
    SEED_SLOT(11, 7, 3, 10, 8),
};
#undef SEED_SLOT

// Tool IDs start at one. The first row has no tool or action.
#ifdef AWL_HOST
void SelectTool(ToolShelf*, ShelfEntry*);
static void IgnoreToolButton(ToolShelf*, ShelfEntry*) {}
static void IgnoreToolScroll(ToolShelf*, s32, ShelfEntry*) {}
static void IgnoreToolFocus(ToolShelf*, ConsoleElement*, bool) {}

#define TOOL_ENTRY(id, up, down, left, right)                                                     \
    {id, NULL, up, down, left, right, id ? SelectTool : IgnoreToolButton, IgnoreToolButton,         \
     IgnoreToolButton, IgnoreToolButton, IgnoreToolButton, IgnoreToolButton, IgnoreToolButton,      \
     IgnoreToolScroll, IgnoreToolFocus}
ShelfEntry toolShelfButtons[] = {
    TOOL_ENTRY(0, 0, 0, 0, 0),
#else
Action SelectTool;
#define TOOL_ENTRY(id, up, down, left, right) {id, NULL, {up, down, left, right}, CONFIRM_ONLY(SelectTool)}
Button toolShelfButtons[] = {
    {0, NULL, {0, 0, 0, 0}, CONFIRM_ONLY(IgnoreButton)},
#endif
    TOOL_ENTRY(1, 17, 17, 1, 2),
    TOOL_ENTRY(2, 18, 18, 1, 3),
    TOOL_ENTRY(3, 19, 19, 2, 4),
    TOOL_ENTRY(4, 20, 20, 3, 5),
    TOOL_ENTRY(5, 6, 21, 4, 6),
    TOOL_ENTRY(6, 21, 5, 5, 7),
    TOOL_ENTRY(7, 6, 22, 5, 8),
    TOOL_ENTRY(8, 8, 8, 22, 9),
    TOOL_ENTRY(9, 9, 9, 8, 10),
    TOOL_ENTRY(10, 10, 10, 9, 11),
    TOOL_ENTRY(11, 11, 11, 10, 12),
    TOOL_ENTRY(12, 12, 12, 11, 13),
    TOOL_ENTRY(13, 13, 13, 12, 14),
    TOOL_ENTRY(14, 14, 14, 13, 15),
    TOOL_ENTRY(15, 16, 16, 14, 15),
    TOOL_ENTRY(16, 15, 15, 14, 16),
    TOOL_ENTRY(17, 1, 1, 17, 18),
    TOOL_ENTRY(18, 2, 2, 17, 19),
    TOOL_ENTRY(19, 3, 3, 18, 20),
    TOOL_ENTRY(20, 4, 4, 19, 21),
    TOOL_ENTRY(21, 5, 5, 20, 22),
    TOOL_ENTRY(22, 7, 7, 21, 8),
};

#undef TOOL_ENTRY

#ifdef AWL_HOST
static void SkipStallButton(BarnMenu*, BarnButton*) {}
static void SkipStallScroll(BarnMenu*, s32, BarnButton*) {}
static void SkipStallFocus(BarnMenu*, ConsoleItem*, bool) {}
#define STALL_BUTTON(id, up, down, left, right)                                                     \
    {id, NULL, up, down, left, right, SelectStall, SkipStallButton, SkipStallButton,               \
     SkipStallButton, SkipStallButton, SkipStallButton, SkipStallButton, SkipStallScroll,           \
     SkipStallFocus, 0, 0, 0}

BarnButton feedBoxButtons[BarnMenu::StallCount] = {
#else
#define STALL_BUTTON(id, up, down, left, right)                                                     \
    {id, NULL, {up, down, left, right}, CONFIRM_ONLY(SelectStall)}

Button feedBoxButtons[] = {
#endif
    STALL_BUTTON(0, 2, 6, 1, 1),
    STALL_BUTTON(1, 3, 7, 0, 0),
    STALL_BUTTON(2, 4, 0, 3, 3),
    STALL_BUTTON(3, 5, 1, 2, 2),
    STALL_BUTTON(4, 6, 2, 5, 5),
    STALL_BUTTON(5, 7, 3, 4, 4),
    STALL_BUTTON(6, 0, 4, 7, 7),
    STALL_BUTTON(7, 1, 5, 6, 6),
};

#undef STALL_BUTTON
#undef CONFIRM_ONLY
}
} // namespace ConsoleInput
