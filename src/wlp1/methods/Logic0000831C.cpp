#ifdef AWL_HOST
#include "wlp1/CookingMenu.h"

extern "C" {
void BuildCookingCategoryOptions(CookingMenu*);
void PositionCookingCategoryCursor(CookingMenu*);
void SelectCookingIngredient(CookingMenu*);
s32 CancelCookingSelection(CookingMenu*);
void BuildCookingMenuSlots(CookingMenu*);
void UpdateCookingMenuWidgets(CookingMenu*);
void HandleCookingMenuInput(CookingMenu*, u32, u32);
void DrawCookingMenuWidgets(CookingMenu*);
void BeginCookingSelection(CookingMenu*);
s32 UpdateCookingSelectionInput(CookingMenu*);
void FinalizeCookingMenuResult(CookingMenu*);
void ShowCookingMenuPrompt(CookingMenu*, const s32*, s32);
void HandleCookingPromptResult(CookingMenu*, const s32*);
}

CookingMenu::CookingMenu() : step(0), index(0), total(0), category(6) {
    BuildSlots();
    BuildCookingCategoryOptions(this);
    PositionCookingCategoryCursor(this);
    UpdateItems();
    UpdatePageArrows();
}

CookingMenu::~CookingMenu() {}
void CookingMenu::BuildSlots() { BuildCookingMenuSlots(this); }
void CookingMenu::SelectItem() { SelectCookingIngredient(this); }
void CookingMenu::CancelSelection() { CancelCookingSelection(this); }
void CookingMenu::UpdateWidgets() { UpdateCookingMenuWidgets(this); }
void CookingMenu::HandleControls(u32 repeat, u32 pressed) {
    HandleCookingMenuInput(this, repeat, pressed);
}
void CookingMenu::DrawWidgets() { DrawCookingMenuWidgets(this); }
u8 CookingMenu::BeginSelection() {
    BeginCookingSelection(this);
    return 0;
}
s32 CookingMenu::UpdateSelectionInput() { return UpdateCookingSelectionInput(this); }
void CookingMenu::OnClose() { FinalizeCookingMenuResult(this); }
void CookingMenu::FinishRequest(const s32& type, s32 offset) {
    ShowCookingMenuPrompt(this, &type, offset);
}
void CookingMenu::FinishClear(const s32& type) { HandleCookingPromptResult(this, &type); }
#else
#include "game/RucksackPages.h"

namespace RucksackPages {
extern "C" {
void BuildCookingCategoryOptions(Cooking*);
void PositionCookingCategoryCursor(Cooking*);
}

Cooking::Cooking() : step(0), index(0), category(6) {
    BuildSlots();
    BuildCookingCategoryOptions(this);
    PositionCookingCategoryCursor(this);
    UpdateItems();
    UpdatePageArrows();
}
} // namespace RucksackPages
#endif
