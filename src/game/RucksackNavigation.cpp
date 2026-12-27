#include "game/RucksackNavigation.h"

#define BUTTON(id, up, down, left, right, confirm, focus, kind, label, help)             \
    {id, NULL, up, down, left, right, confirm, CancelRucksackSelection,                  \
     IgnoreRucksackAction, ShowRucksackHelp, IgnoreRucksackAction, PreviousRucksackPage, \
     NextRucksackPage, ScrollRucksackTabs, focus, kind, label, help}
#define ITEM(id, up, down, left, right)                                                  \
    BUTTON(id, up, down, left, right, SelectRucksackItem, FocusRucksackItem,             \
           RucksackButton::ItemLabel, 0, 0)
#define TAB(id, up, left, right, label, help)                                            \
    BUTTON(id, up, RucksackButton::Hand, left, right, SelectRucksackTab,                 \
           IgnoreRucksackFocus, RucksackButton::FixedLabel, label, help)

RucksackButton rucksackNavigation[RucksackButton::Count] = {
    // Each row wraps horizontally. Vertical movement goes through the hand
    // above the grid and the active category below it.
    ITEM(0, RucksackButton::Hand, 5, 4, 1),
    ITEM(1, RucksackButton::Hand, 6, 0, 2),
    ITEM(2, RucksackButton::Hand, 7, 1, 3),
    ITEM(3, RucksackButton::Hand, 8, 2, 4),
    ITEM(4, RucksackButton::Hand, 9, 3, 0),

    ITEM(5, 0, 10, 9, 6),
    ITEM(6, 1, 11, 5, 7),
    ITEM(7, 2, 12, 6, 8),
    ITEM(8, 3, 13, 7, 9),
    ITEM(9, 4, 14, 8, 5),

    ITEM(10, 5, 15, 14, 11),
    ITEM(11, 6, 16, 10, 12),
    ITEM(12, 7, 17, 11, 13),
    ITEM(13, 8, 18, 12, 14),
    ITEM(14, 9, 19, 13, 10),

    ITEM(15, 10, 20, 19, 16),
    ITEM(16, 11, 21, 15, 17),
    ITEM(17, 12, 22, 16, 18),
    ITEM(18, 13, 23, 17, 19),
    ITEM(19, 14, 24, 18, 15),

    ITEM(20, 15, RucksackButton::CurrentTab, 24, 21),
    ITEM(21, 16, RucksackButton::CurrentTab, 20, 22),
    ITEM(22, 17, RucksackButton::CurrentTab, 21, 23),
    ITEM(23, 18, RucksackButton::CurrentTab, 22, 24),
    ITEM(24, 19, RucksackButton::CurrentTab, 23, 20),

    // Fixed captions use message bank 0x41. Y opens the corresponding help.
    TAB(25, 20, RucksackButton::LeftEdge, 26, 297, 199),
    TAB(26, 20, 25, 27, 298, 200),
    TAB(27, 21, 26, 28, 299, 201),
    TAB(28, 22, 27, 29, 300, 202),
    TAB(29, 23, 28, 30, 301, 203),
    TAB(30, 24, 29, 31, 302, 204),
    TAB(31, 24, 30, RucksackButton::RightEdge, 303, 205),

    BUTTON(RucksackButton::Hand, RucksackButton::CurrentTab, 0, RucksackButton::Hand,
           RucksackButton::Hand, SelectHeldItem, IgnoreRucksackFocus,
           RucksackButton::ItemLabel, 0, 0),

    // With no edge widgets attached, the cursor skips both edges to wrap the tabs.
    BUTTON(RucksackButton::LeftEdge, RucksackButton::RightEdge, RucksackButton::RightEdge,
           RucksackButton::RightEdge, 25, IgnoreRucksackAction, IgnoreRucksackFocus,
           RucksackButton::FixedLabel, 304, 206),
    BUTTON(RucksackButton::RightEdge, RucksackButton::LeftEdge, RucksackButton::LeftEdge,
           31, RucksackButton::LeftEdge, IgnoreRucksackAction, IgnoreRucksackFocus,
           RucksackButton::FixedLabel, 305, 207),
};

#undef TAB
#undef ITEM
#undef BUTTON
