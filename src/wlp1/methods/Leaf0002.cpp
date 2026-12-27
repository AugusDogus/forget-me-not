#include "game/MenuAnchor.h"

extern "C" {

void IgnoreStorageTabSwitch() {}

void IgnoreStorageTabChange() {}

void IgnoreStorageNextCommand() {}

void IgnoreStoragePreviousCommand() {}

s32 GetDefaultStorageLabel() { return 0; }

s32 AllowStorageItemSelection() { return 1; }

s32 GetDefaultStorageDescription() { return 0; }

void IgnoreStorageButton() {}

void IgnoreStorageFocus() {}

void IgnoreRefrigeratorInitialization() {}

void InitializeFoodStockPage() {}

s32 OnNameEntryMenuDraw() { return 0; }

void IgnoreNameEntryButton() {}

void IgnoreNameEntryFocus() {}

void IgnoreConsoleTextNewLine() {}

s32 OnShopMenuDraw() { return 0; }

} // extern "C"

void MenuWidget::SetMode(s32) {}
