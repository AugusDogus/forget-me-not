#include "game/ThisAdjust.h"

SECONDARY_ENTRY(Entry_2_10DF4, 0x18) // DestroyModuleTask
SECONDARY_ENTRY(Entry_2_10DFC, 0x30) // DestroyModuleTask
SECONDARY_ENTRY(Entry_2_10E04, 0x48) // DestroyModuleTask
SECONDARY_ENTRY(Entry_2_10E0C, 0x18) // SkipStorageWindowDraw
SECONDARY_ENTRY(Entry_2_10E14, 0x18) // DestroyStorageScreen
SECONDARY_ENTRY(Entry_2_10E1C, 0x30) // DestroyStorageScreen
SECONDARY_ENTRY(Entry_2_10E24, 0x48) // DestroyStorageScreen
VIRTUAL_ENTRY(Entry_2_10E2C, 0x4DF4, 0x20) // HideStorageRequest
VIRTUAL_ENTRY(Entry_2_10E40, 0x4DF4, 0x20) // ShowStorageRequest
VIRTUAL_ENTRY(Entry_2_10E54, 0x4DF4, 0x20) // OpenStorageDialogue
VIRTUAL_ENTRY(Entry_2_10E68, 0x4DF4, 0x20) // DestroyStorageScreen
VIRTUAL_ENTRY(Entry_2_115E4, 0x44, 0x4DDC) // DestroyRefrigeratorPage
VIRTUAL_ENTRY(Entry_2_115F8, 0x5C, 0x4DC4) // DestroyRefrigeratorPage
VIRTUAL_ENTRY(Entry_2_1160C, 0x74, 0x4DAC) // DestroyRefrigeratorPage
VIRTUAL_ROOT_ENTRY(Entry_2_1165C, 0x20) // DestroyRefrigeratorPage
VIRTUAL_ENTRY(Entry_2_11670, 0x2C, 0x4DF4) // GetRefrigeratorPageCount
VIRTUAL_ENTRY(Entry_2_11684, 0x2C, 0x4DF4) // GetRefrigeratorCapacity
VIRTUAL_ENTRY(Entry_2_11698, 0x2C, 0x4DF4) // CanStoreInRefrigerator
VIRTUAL_ENTRY(Entry_2_116AC, 0x2C, 0x4DF4) // RegisterRefrigeratorControls
VIRTUAL_ENTRY(Entry_2_116C0, 0x2C, 0x4DF4) // IgnoreRefrigeratorInitialization
VIRTUAL_ENTRY(Entry_2_116D4, 0x2C, 0x4DF4) // DestroyRefrigeratorPage
VIRTUAL_ENTRY(Entry_2_11AEC, 0x44, 0x4DDC) // DestroyFoodStockPage
VIRTUAL_ENTRY(Entry_2_11B00, 0x5C, 0x4DC4) // DestroyFoodStockPage
VIRTUAL_ENTRY(Entry_2_11B14, 0x74, 0x4DAC) // DestroyFoodStockPage
VIRTUAL_ROOT_ENTRY(Entry_2_11B28, 0x20) // DestroyFoodStockPage
VIRTUAL_ENTRY(Entry_2_11B3C, 0x2C, 0x4DF4) // GetFoodStockPageCount
VIRTUAL_ENTRY(Entry_2_11B50, 0x2C, 0x4DF4) // GetFoodStockCapacity
VIRTUAL_ENTRY(Entry_2_11B64, 0x2C, 0x4DF4) // CanStoreInFoodStock
VIRTUAL_ENTRY(Entry_2_11B78, 0x2C, 0x4DF4) // RegisterFoodStockControls
VIRTUAL_ENTRY(Entry_2_11B8C, 0x2C, 0x4DF4) // InitializeFoodStockPage
VIRTUAL_ENTRY(Entry_2_11BA0, 0x2C, 0x4DF4) // DestroyFoodStockPage
VIRTUAL_ENTRY(Entry_2_124EC, 0x15C, 0x4DDC) // DestroyShelfPage
VIRTUAL_ENTRY(Entry_2_12500, 0x174, 0x4DC4) // DestroyShelfPage
VIRTUAL_ENTRY(Entry_2_12514, 0x18C, 0x4DAC) // DestroyShelfPage
VIRTUAL_ENTRY(Entry_2_12528, 0x120, 0x20) // DestroyShelfPage
VIRTUAL_ENTRY(Entry_2_1253C, 0x144, 0x4DF4) // GetStoreShelfPageCount
VIRTUAL_ENTRY(Entry_2_12550, 0x144, 0x4DF4) // GetStoreShelfCapacity
VIRTUAL_ENTRY(Entry_2_12564, 0x144, 0x4DF4) // ShelfPageAcceptsItem
VIRTUAL_ENTRY(Entry_2_12578, 0x144, 0x4DF4) // GetShelfPageDescriptionId
VIRTUAL_ENTRY(Entry_2_1258C, 0x144, 0x4DF4) // GetShelfPageLabelId
VIRTUAL_ENTRY(Entry_2_125A0, 0x144, 0x4DF4) // ChangeShelfPageTab
VIRTUAL_ENTRY(Entry_2_125B4, 0x144, 0x4DF4) // SelectShelfPageTab
VIRTUAL_ENTRY(Entry_2_125C8, 0x144, 0x4DF4) // SelectShelfPageItem
VIRTUAL_ENTRY(Entry_2_125DC, 0x144, 0x4DF4) // RegisterShelfPageWidgets
VIRTUAL_ENTRY(Entry_2_125F0, 0x144, 0x4DF4) // InitializeShelfPage
VIRTUAL_ENTRY(Entry_2_12604, 0x144, 0x4DF4) // DestroyShelfPage
VIRTUAL_ENTRY(Entry_2_12EE4, 0x2EC, 0x4DDC) // DestroyDairyPage
VIRTUAL_ENTRY(Entry_2_12EF8, 0x304, 0x4DC4) // DestroyDairyPage
VIRTUAL_ENTRY(Entry_2_12F0C, 0x31C, 0x4DAC) // DestroyDairyPage
VIRTUAL_ENTRY(Entry_2_12F20, 0x2B0, 0x20) // DestroyDairyPage
VIRTUAL_ENTRY(Entry_2_12F34, 0x2D4, 0x4DF4) // GetDairyShipmentPageCount
VIRTUAL_ENTRY(Entry_2_12F48, 0x2D4, 0x4DF4) // GetDairyShipmentCapacity
VIRTUAL_ENTRY(Entry_2_12F5C, 0x2D4, 0x4DF4) // DairyPageAcceptsItem
VIRTUAL_ENTRY(Entry_2_12F70, 0x2D4, 0x4DF4) // GetDairyPageDescriptionId
VIRTUAL_ENTRY(Entry_2_12F84, 0x2D4, 0x4DF4) // GetDairyPageLabelId
VIRTUAL_ENTRY(Entry_2_12F98, 0x2D4, 0x4DF4) // OnDairyPageZButton
VIRTUAL_ENTRY(Entry_2_12FAC, 0x2D4, 0x4DF4) // RequestDairyPageTransition
VIRTUAL_ENTRY(Entry_2_12FC0, 0x2D4, 0x4DF4) // RegisterDairyPageWidgets
VIRTUAL_ENTRY(Entry_2_12FD4, 0x2D4, 0x4DF4) // InitializeDairyPage
VIRTUAL_ENTRY(Entry_2_12FE8, 0x2D4, 0x4DF4) // DestroyDairyPage
VIRTUAL_ENTRY(Entry_2_13CAC, 0x404, 0x4DDC) // DestroyCropPage
VIRTUAL_ENTRY(Entry_2_13CC0, 0x41C, 0x4DC4) // DestroyCropPage
VIRTUAL_ENTRY(Entry_2_13CD4, 0x434, 0x4DAC) // DestroyCropPage
VIRTUAL_ENTRY(Entry_2_13CE8, 0x3C8, 0x20) // DestroyCropPage
VIRTUAL_ENTRY(Entry_2_13CFC, 0x3EC, 0x4DF4) // GetCropShipmentPageCount
VIRTUAL_ENTRY(Entry_2_13D10, 0x3EC, 0x4DF4) // GetCropShipmentCapacity
VIRTUAL_ENTRY(Entry_2_13D24, 0x3EC, 0x4DF4) // CropPageAcceptsItem
VIRTUAL_ENTRY(Entry_2_13D38, 0x3EC, 0x4DF4) // GetCropPageDescriptionId
VIRTUAL_ENTRY(Entry_2_13D4C, 0x3EC, 0x4DF4) // GetCropPageLabelId
VIRTUAL_ENTRY(Entry_2_13D60, 0x3EC, 0x4DF4) // OnCropPageZButton
VIRTUAL_ENTRY(Entry_2_13D74, 0x3EC, 0x4DF4) // RequestCropPageTransition
VIRTUAL_ENTRY(Entry_2_13D88, 0x3EC, 0x4DF4) // ChangeCropPageTab
VIRTUAL_ENTRY(Entry_2_13D9C, 0x3EC, 0x4DF4) // SelectCropPageTab
VIRTUAL_ENTRY(Entry_2_13DB0, 0x3EC, 0x4DF4) // SelectCropPageItem
VIRTUAL_ENTRY(Entry_2_13DC4, 0x3EC, 0x4DF4) // RegisterCropPageWidgets
VIRTUAL_ENTRY(Entry_2_13DD8, 0x3EC, 0x4DF4) // InitializeCropPage
VIRTUAL_ENTRY(Entry_2_13DEC, 0x3EC, 0x4DF4) // DestroyCropPage
SECONDARY_ENTRY(Entry_2_168F4, 0x18) // OnNameEntryMenuDraw
SECONDARY_ENTRY(Entry_2_168FC, 0x18) // DestroyNameEntryMenu
SECONDARY_ENTRY(Entry_2_16904, 0x30) // DestroyNameEntryMenu
SECONDARY_ENTRY(Entry_2_1690C, 0x48) // DestroyNameEntryMenu
VIRTUAL_ENTRY(Entry_2_16914, 0x1170, 0x20) // FinishNameEntryPrompt
VIRTUAL_ENTRY(Entry_2_16928, 0x1170, 0x20) // StartNameEntryPrompt
VIRTUAL_ENTRY(Entry_2_1693C, 0x1170, 0x20) // DestroyNameEntryMenu
