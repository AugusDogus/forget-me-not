#include "dolphin/types.h"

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
    {0, NULL, {15, 5, 20, 1}, STORAGE_SLOT},
    {1, NULL, {16, 6, 0, 2}, STORAGE_SLOT},
    {2, NULL, {17, 7, 1, 3}, STORAGE_SLOT},
    {3, NULL, {18, 8, 2, 4}, STORAGE_SLOT},
    {4, NULL, {19, 9, 3, 5}, STORAGE_SLOT},
    {5, NULL, {0, 10, 20, 6}, STORAGE_SLOT},
    {6, NULL, {1, 11, 5, 7}, STORAGE_SLOT},
    {7, NULL, {2, 12, 6, 8}, STORAGE_SLOT},
    {8, NULL, {3, 13, 7, 9}, STORAGE_SLOT},
    {9, NULL, {4, 21, 8, 9}, STORAGE_SLOT},

    {10, NULL, {5, 15, 23, 11}, STORAGE_SLOT},
    {11, NULL, {6, 16, 10, 12}, STORAGE_SLOT},
    {12, NULL, {7, 17, 11, 13}, STORAGE_SLOT},
    {13, NULL, {8, 18, 12, 14}, STORAGE_SLOT},
    {14, NULL, {21, 19, 13, 15}, STORAGE_SLOT},
    {15, NULL, {10, 0, 24, 16}, STORAGE_SLOT},
    {16, NULL, {11, 1, 15, 17}, STORAGE_SLOT},
    {17, NULL, {12, 2, 16, 18}, STORAGE_SLOT},
    {18, NULL, {13, 3, 17, 19}, STORAGE_SLOT},
    {19, NULL, {14, 4, 18, 19}, STORAGE_SLOT},

    {20, NULL, {24, 23, 5, 0}, STORAGE_COMMAND(StorageConfirm)},
    {21, NULL, {9, 14, 22, 22}, STORAGE_COMMAND(SwitchStorageTab), 1, 1, 1},
    {22, NULL, {9, 15, 21, 21}, STORAGE_COMMAND(SwitchStorageTab), 1, 1, 1},
    {23, NULL, {20, 24, 15, 10}, STORAGE_COMMAND(OpenSelectedStoragePage), 1, 1, 1},
    {24, NULL, {23, 20, 19, 15}, STORAGE_COMMAND(OpenSelectedStoragePage), 1, 1, 1},
};

#undef STORAGE_COMMAND
#undef STORAGE_SLOT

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

// The selector resolves this link to the current one of the three category tabs.
enum { CurrentTab = 44 };

extern const Button inventoryButtons[] = {
    {0, NULL, {CurrentTab, 8, 34, 1}, INVENTORY_CELL},
    {1, NULL, {CurrentTab, 9, 0, 2}, INVENTORY_CELL},
    {2, NULL, {CurrentTab, 10, 1, 3}, INVENTORY_CELL},
    {3, NULL, {CurrentTab, 11, 2, 4}, INVENTORY_CELL},
    {4, NULL, {CurrentTab, 12, 3, 5}, INVENTORY_CELL},
    {5, NULL, {CurrentTab, 13, 4, 6}, INVENTORY_CELL},
    {6, NULL, {CurrentTab, 14, 5, 7}, INVENTORY_CELL},
    {7, NULL, {CurrentTab, 15, 6, 34}, INVENTORY_CELL},

    {8, NULL, {0, 16, 35, 9}, INVENTORY_CELL},
    {9, NULL, {1, 17, 8, 10}, INVENTORY_CELL},
    {10, NULL, {2, 18, 9, 11}, INVENTORY_CELL},
    {11, NULL, {3, 19, 10, 12}, INVENTORY_CELL},
    {12, NULL, {4, 20, 11, 13}, INVENTORY_CELL},
    {13, NULL, {5, 21, 12, 14}, INVENTORY_CELL},
    {14, NULL, {6, 22, 13, 15}, INVENTORY_CELL},
    {15, NULL, {7, 23, 14, 35}, INVENTORY_CELL},

    {16, NULL, {8, 24, 36, 17}, INVENTORY_CELL},
    {17, NULL, {9, 25, 16, 18}, INVENTORY_CELL},
    {18, NULL, {10, 26, 17, 19}, INVENTORY_CELL},
    {19, NULL, {11, 27, 18, 20}, INVENTORY_CELL},
    {20, NULL, {12, 28, 19, 21}, INVENTORY_CELL},
    {21, NULL, {13, 29, 20, 22}, INVENTORY_CELL},
    {22, NULL, {14, 30, 21, 23}, INVENTORY_CELL},
    {23, NULL, {15, 31, 22, 36}, INVENTORY_CELL},

    {24, NULL, {16, 40, 36, 25}, INVENTORY_CELL},
    {25, NULL, {17, 40, 24, 26}, INVENTORY_CELL},
    {26, NULL, {18, 40, 25, 27}, INVENTORY_CELL},
    {27, NULL, {19, 40, 26, 28}, INVENTORY_CELL},
    {28, NULL, {20, 40, 27, 29}, INVENTORY_CELL},
    {29, NULL, {21, 40, 28, 30}, INVENTORY_CELL},
    {30, NULL, {22, 40, 29, 31}, INVENTORY_CELL},
    {31, NULL, {23, 40, 30, 36}, INVENTORY_CELL},

    {32, NULL, {36, 33, 40, 40}, INVENTORY_COMMAND(OnRegisterDateButton, IgnoreScroll), 1, 306, 208},
    {33, NULL, {32, 34, 41, 41}, INVENTORY_COMMAND(OnRegisterDateButton, IgnoreScroll), 1, 307, 209},
    {34, NULL, {33, 35, 7, 0}, INVENTORY_COMMAND(OnRegisterCropShipmentButton, ChangeInventoryTab), 1, 308, 210},
    {35, NULL, {34, 36, 15, 8}, INVENTORY_COMMAND(OnRegisterDairyShipmentButton, ChangeInventoryTab), 1, 309, 211},
    {36, NULL, {35, 32, 31, 24}, INVENTORY_COMMAND(OnRegisterOrderButton, ChangeInventoryTab), 1, 310, 212},
    {37, NULL, {33, 0, 39, 38}, INVENTORY_COMMAND(SelectInventoryTab, ChangeInventoryTab), 1, 311, 213},
    {38, NULL, {42, 2, 37, 39}, INVENTORY_COMMAND(SelectInventoryTab, ChangeInventoryTab), 1, 312, 214},
    {39, NULL, {42, 5, 38, 37}, INVENTORY_COMMAND(SelectInventoryTab, ChangeInventoryTab), 1, 313, 215},
    {40, NULL, {24, 41, 33, 33}, INVENTORY_COMMAND(IgnoreButton, ChangeInventoryTab), 1, 314, 216},
    {41, NULL, {40, 42, 33, 33}, INVENTORY_COMMAND(IgnoreButton, ChangeInventoryTab), 1, 315, 217},
    {42, NULL, {41, CurrentTab, 33, 33}, INVENTORY_COMMAND(IgnoreButton, ChangeInventoryTab), 1, 316, 218},
};

#undef INVENTORY_COMMAND
#undef INVENTORY_CELL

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

#undef NAME_ACTIONS

Action OnAnimalOrderButton, OnItemOrderButton, OnUpgradeOrderButton, OnAnimalSaleButton, OnOrderSummaryButton, OnOrderReturnToRegister;
Action OrderHelp;

#define ORDER_ACTIONS(confirm)                                                                     \
    {confirm, IgnoreButton, IgnoreButton, OrderHelp, IgnoreButton, IgnoreButton, IgnoreButton,       \
     IgnoreScroll, IgnoreFocus}

Button orderButtons[] = {
    {0, NULL, {5, 1, 7, 7}, ORDER_ACTIONS(OnAnimalOrderButton), 1, 317, 219},
    {1, NULL, {0, 2, 7, 7}, ORDER_ACTIONS(OnItemOrderButton), 1, 318, 220},
    {2, NULL, {1, 3, 7, 7}, ORDER_ACTIONS(OnItemOrderButton), 1, 319, 221},
    {3, NULL, {2, 4, 6, 6}, ORDER_ACTIONS(OnItemOrderButton), 1, 320, 222},
    {4, NULL, {3, 5, 6, 6}, ORDER_ACTIONS(OnUpgradeOrderButton), 1, 321, 223},
    {5, NULL, {4, 0, 6, 6}, ORDER_ACTIONS(OnAnimalSaleButton), 1, 322, 224},
    {6, NULL, {7, 7, 3, 3}, ORDER_ACTIONS(OnOrderReturnToRegister), 1, 323, 225},
    {7, NULL, {6, 6, 2, 2}, ORDER_ACTIONS(OnOrderSummaryButton), 1, 324, 226},
};

#undef ORDER_ACTIONS

Action SelectSeed, SelectTool, SelectStall;

#define CONFIRM_ONLY(confirm)                                                                      \
    {confirm, IgnoreButton, IgnoreButton, IgnoreButton, IgnoreButton, IgnoreButton, IgnoreButton,    \
     IgnoreScroll, IgnoreFocus}

Button seedShelfButtons[] = {
    {0, NULL, {8, 4, 3, 1}, CONFIRM_ONLY(SelectSeed), 1, 338, 241},
    {1, NULL, {9, 5, 0, 2}, CONFIRM_ONLY(SelectSeed), 1, 338, 241},
    {2, NULL, {10, 6, 1, 3}, CONFIRM_ONLY(SelectSeed), 1, 338, 241},
    {3, NULL, {11, 7, 2, 0}, CONFIRM_ONLY(SelectSeed), 1, 338, 241},
    {4, NULL, {0, 8, 7, 5}, CONFIRM_ONLY(SelectSeed), 1, 338, 241},
    {5, NULL, {1, 9, 4, 6}, CONFIRM_ONLY(SelectSeed), 1, 338, 241},
    {6, NULL, {2, 10, 5, 7}, CONFIRM_ONLY(SelectSeed), 1, 338, 241},
    {7, NULL, {3, 11, 6, 4}, CONFIRM_ONLY(SelectSeed), 1, 338, 241},
    {8, NULL, {4, 0, 11, 9}, CONFIRM_ONLY(SelectSeed), 1, 338, 241},
    {9, NULL, {5, 1, 8, 10}, CONFIRM_ONLY(SelectSeed), 1, 338, 241},
    {10, NULL, {6, 2, 9, 11}, CONFIRM_ONLY(SelectSeed), 1, 338, 241},
    {11, NULL, {7, 3, 10, 8}, CONFIRM_ONLY(SelectSeed), 1, 338, 241},
};

// Tool IDs start at one. The first row has no tool or action.
Button toolShelfButtons[] = {
    {0, NULL, {0, 0, 0, 0}, CONFIRM_ONLY(IgnoreButton)},
    {1, NULL, {17, 17, 1, 2}, CONFIRM_ONLY(SelectTool)},
    {2, NULL, {18, 18, 1, 3}, CONFIRM_ONLY(SelectTool)},
    {3, NULL, {19, 19, 2, 4}, CONFIRM_ONLY(SelectTool)},
    {4, NULL, {20, 20, 3, 5}, CONFIRM_ONLY(SelectTool)},
    {5, NULL, {6, 21, 4, 6}, CONFIRM_ONLY(SelectTool)},
    {6, NULL, {21, 5, 5, 7}, CONFIRM_ONLY(SelectTool)},
    {7, NULL, {6, 22, 5, 8}, CONFIRM_ONLY(SelectTool)},
    {8, NULL, {8, 8, 22, 9}, CONFIRM_ONLY(SelectTool)},
    {9, NULL, {9, 9, 8, 10}, CONFIRM_ONLY(SelectTool)},
    {10, NULL, {10, 10, 9, 11}, CONFIRM_ONLY(SelectTool)},
    {11, NULL, {11, 11, 10, 12}, CONFIRM_ONLY(SelectTool)},
    {12, NULL, {12, 12, 11, 13}, CONFIRM_ONLY(SelectTool)},
    {13, NULL, {13, 13, 12, 14}, CONFIRM_ONLY(SelectTool)},
    {14, NULL, {14, 14, 13, 15}, CONFIRM_ONLY(SelectTool)},
    {15, NULL, {16, 16, 14, 15}, CONFIRM_ONLY(SelectTool)},
    {16, NULL, {15, 15, 14, 16}, CONFIRM_ONLY(SelectTool)},
    {17, NULL, {1, 1, 17, 18}, CONFIRM_ONLY(SelectTool)},
    {18, NULL, {2, 2, 17, 19}, CONFIRM_ONLY(SelectTool)},
    {19, NULL, {3, 3, 18, 20}, CONFIRM_ONLY(SelectTool)},
    {20, NULL, {4, 4, 19, 21}, CONFIRM_ONLY(SelectTool)},
    {21, NULL, {5, 5, 20, 22}, CONFIRM_ONLY(SelectTool)},
    {22, NULL, {7, 7, 21, 8}, CONFIRM_ONLY(SelectTool)},
};

Button feedBoxButtons[] = {
    {0, NULL, {2, 6, 1, 1}, CONFIRM_ONLY(SelectStall)},
    {1, NULL, {3, 7, 0, 0}, CONFIRM_ONLY(SelectStall)},
    {2, NULL, {4, 0, 3, 3}, CONFIRM_ONLY(SelectStall)},
    {3, NULL, {5, 1, 2, 2}, CONFIRM_ONLY(SelectStall)},
    {4, NULL, {6, 2, 5, 5}, CONFIRM_ONLY(SelectStall)},
    {5, NULL, {7, 3, 4, 4}, CONFIRM_ONLY(SelectStall)},
    {6, NULL, {0, 4, 7, 7}, CONFIRM_ONLY(SelectStall)},
    {7, NULL, {1, 5, 6, 6}, CONFIRM_ONLY(SelectStall)},
};

#undef CONFIRM_ONLY
}
} // namespace ConsoleInput
